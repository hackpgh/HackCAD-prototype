#include "core/params/stock_sizes.h"

#include "core/params/names.h"
#include "core/params/parameters.h"
#include "core/params/sizes.h"

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

/** A size the board is bought in, in mm; nothing when it is not known. */
std::optional<double> bought(const Source &source, std::string_view name) {
    const auto actual = source.unknown.find("actual");
    const auto *size = actual == source.unknown.end() ? nullptr : actual->second.member(name);
    if (size && size->as<double>())
        return *size->as<double>();
    const auto value = source.values.find(name);
    return value == source.values.end() || milled(source) ? std::nullopt : std::optional(value->second);
}

/** Whether what a formula of the project stands on is a stock, directly or through parameters. */
bool stands_on_stock(const Names &names, const std::string &formula) {
    std::set<std::string> seen;
    auto todo = names.meanings(formula, PROJECT);
    while (!todo.empty()) {
        const auto id = std::move(todo.back());
        todo.pop_back();
        if (id.starts_with("stock.") || id.find(".stock.") != std::string::npos)
            return true;
        const auto *parameter = names.parameter(id);
        if (!parameter || !seen.insert(id).second)
            continue;
        const auto more = names.meanings(parameter->formula, formula_scope(*parameter));
        todo.insert(todo.end(), more.begin(), more.end());
    }
    return false;
}

} // namespace

void change_stocks(Model &model, const StockChange &change) {
    for (const auto &[setting, key] : {std::pair(&Model::stock, "stock"), {&Model::next_stock, "next"}, {&Model::laid_stock, "laid"}})
        if (model.*setting)
            model.*setting = change(model.*setting, key);
    for (auto &part : model.parts) {
        if (!part->stock)
            continue;
        auto stock = change(part->stock, part->id + ".stock");
        if (stock == part->stock)
            continue;
        Part copy = *part;
        copy.stock = std::move(stock);
        part = std::make_shared<const Part>(std::move(copy));
    }
}

std::vector<std::shared_ptr<const Source>> stocks_of(const Model &model) {
    std::vector<std::shared_ptr<const Source>> result;
    const auto add = [&](const std::shared_ptr<const Source> &stock) {
        if (stock && std::ranges::none_of(result, [&](const auto &one) { return one->id == stock->id; }))
            result.push_back(stock);
    };
    add(model.stock);
    for (const auto &part : model.parts)
        add(part->stock);
    add(model.next_stock);
    add(model.laid_stock);
    return result;
}

const json::Value *milled(const Source &source) {
    const auto found = source.unknown.find("milled");
    return found == source.unknown.end() ? nullptr : &found->second;
}

bool milled_square(const Source &source) {
    const auto *milling = milled(source);
    const auto *kind = milling ? milling->member("kind") : nullptr;
    return kind && kind->as<std::string>() && *kind->as<std::string>() == "square";
}

Result milled_size(const Names &names, const Source &source) {
    const auto *milling = milled(source);
    if (!milling)
        return Problem{"This board is not milled", 0};
    if (stands_on_stock(names, formula_text(*milling)))
        return Problem{"A board can't be milled to a size that comes from a stock", 0};
    auto result = field_value(names, PROJECT, *milling, Kind::length);
    const auto *size = std::get_if<Quantity>(&result);
    if (!size)
        return result;
    if (!fits(*size))
        return Problem{std::string("The milled size ") + (size->value <= 0 ? NOT_POSITIVE : OUT_OF_RANGE), 0};
    constexpr double SLACK = 1e-6;
    if (const auto thickness = bought(source, "thickness"); thickness && size->value > *thickness + SLACK)
        return Problem{"A board can't be milled thicker than it is", 0};
    if (const auto width = bought(source, "width"); milled_square(source) && width && size->value > *width + SLACK)
        return Problem{"A board can't be milled wider than it is", 0};
    return result;
}

std::shared_ptr<const Source> with_values(const Names &names, const std::shared_ptr<const Source> &source) {
    auto values = source->values;
    if (source->unknown.contains("actual"))
        for (const auto *name : {"thickness", "width", "length", "wall"})
            if (const auto size = bought(*source, name); size && (!milled(*source) || std::string_view(name) == "length" ||
                                                                  (std::string_view(name) == "width" && !milled_square(*source))))
                values[name] = *size;
    if (milled(*source)) {
        const auto result = milled_size(names, *source);
        if (const auto *size = std::get_if<Quantity>(&result)) {
            values["thickness"] = size->value;
            if (milled_square(*source))
                values["width"] = size->value;
        }
    }
    if (values == source->values)
        return source;
    auto copy = *source;
    copy.values = std::move(values);
    return std::make_shared<const Source>(std::move(copy));
}

std::vector<std::string> settle_stocks(Model &model, const std::set<std::string, std::less<>> &ids) {
    if (std::ranges::none_of(stocks_of(model), [](const auto &stock) { return milled(*stock); }))
        return {};
    const Model settled = model; // what the names stand for, while the stocks change
    const Names names(settled);
    std::vector<std::string> changed;
    change_stocks(model, [&](const std::shared_ptr<const Source> &stock, const std::string &key) {
        if (!milled(*stock))
            return stock;
        const auto used = names.meanings(formula_text(*milled(*stock)), PROJECT);
        if (std::ranges::none_of(used, [&](const std::string &id) { return is_among(ids, id); }))
            return stock;
        auto now = with_values(names, stock);
        if (now != stock)
            changed.push_back(key);
        return now;
    });
    return changed;
}

std::optional<Refusal> refuse_milled(const Model &before, const Model &after) {
    std::optional<Names> now, then;
    for (const auto &stock : stocks_of(after)) {
        if (!milled(*stock))
            continue;
        if (!now)
            now.emplace(after);
        const auto result = milled_size(*now, *stock);
        const auto *problem = std::get_if<Problem>(&result);
        if (!problem)
            continue;
        if (!then)
            then.emplace(before);
        const auto old = stocks_of(before);
        const auto same = std::ranges::find_if(old, [&](const auto &one) { return one->id == stock->id; });
        if (same != old.end() && milled(**same) && std::holds_alternative<Problem>(milled_size(*then, **same)))
            continue; // a project from elsewhere that had it already can still be changed
        return Refusal{problem->reason};
    }
    return std::nullopt;
}

} // namespace core::params
