#include "core/stock/project.h"

#include "core/params/names.h"
#include "core/params/parameters.h"
#include "core/params/sizes.h"
#include "core/params/stock_sizes.h"
#include "core/session.h"
#include "core/stock/cut.h"
#include "core/stock/cut_list.h"
#include "core/stock/glue_up.h"
#include "core/stock/library.h"
#include "core/units.h"

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace stock {
namespace {

using Copy = std::shared_ptr<const core::Source>;
using Outcome = std::variant<core::Applied, core::Refusal>;

bool is_set(const json::Value &args, std::string_view name) {
    const auto *member = args.member(name);
    const auto *yes = member ? member->as<bool>() : nullptr;
    return yes && *yes;
}

std::string words(const json::Value *value) {
    const auto *text = value ? value->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

/** Chooses a stock, or none, for the project, for parts, for the parts drawn next or as the board at the origin (R-WOOD-002 C2, C6, C7). */
Outcome use_stock(const core::Model &before, const json::Value &args) {
    const auto *listed = args.member("parts") ? args.member("parts")->as<json::Array>() : nullptr;
    const bool project = is_set(args, "project"), next = is_set(args, "next"), laid = is_set(args, "laid");
    if (!project && !next && !laid && (!listed || listed->empty()))
        return core::Refusal{"Say what the stock is for: the project, parts, what is drawn next or the board at the origin."};
    std::set<std::string, std::less<>> parts;
    if (listed)
        for (const auto &one : *listed)
            parts.insert(words(&one));
    for (const auto &id : parts)
        if (std::ranges::none_of(before.parts, [&](const auto &part) { return part->id == id; }))
            return core::Refusal{"There is no part " + id + "."};
    core::Applied result{before, "Stock"};
    auto &model = result.model;
    Copy chosen;
    if (const auto *given = args.member("stock")) {
        chosen = core::read_source(*given);
        // A stock has one size in a project: the copy that is there counts, with what was changed in it.
        if (auto own = own_copy(before, chosen->id))
            chosen = std::move(own);
        result.name = chosen->name;
    }
    std::vector<std::string> changed;
    if (project) {
        model.stock = chosen;
        model.next_stock = nullptr; // the last choice counts
        changed.emplace_back("stock");
    }
    if (next)
        model.next_stock = chosen;
    if (laid)
        model.laid_stock = chosen;
    for (auto &part : model.parts)
        if (parts.contains(part->id)) {
            core::Part copy = *part;
            copy.stock = chosen;
            part = std::make_shared<const core::Part>(std::move(copy));
            changed.push_back(part->id + ".stock");
        }
    core::params::settle(model, changed);
    return result;
}

/** Sets what a stock is milled to; without a `kind` that mills, it has its rough size again. */
std::optional<core::Refusal> mill(core::Model &model, core::Source &source, const json::Value &wish) {
    const auto kind = words(wish.member("kind"));
    if (kind == "none") {
        source.unknown.erase("milled");
        return std::nullopt;
    }
    if (entry_of(source).form != "rough")
        return core::Refusal{"Only a rough board is milled. Edit the actual sizes of " + source.name + " instead."};
    const auto formula = words(wish.member("formula"));
    if (formula.empty())
        return core::Refusal{"The milled size is missing."};
    auto taken = core::params::take(model, core::params::PROJECT, formula, core::params::Kind::length);
    if (const auto *refusal = std::get_if<core::Refusal>(&taken))
        return core::Refusal{refusal->reason.starts_with("must ") ? "The milled size " + refusal->reason : refusal->reason};
    auto kept = std::get<core::params::Taken>(taken).kept;
    auto milled = *kept.as<json::Object>();
    milled["kind"] = {kind};
    source.unknown["milled"] = {std::move(milled)};
    return std::nullopt;
}

/** Changes the sizes that a stock has in the project, or what it is milled to; every part that uses it follows (R-WOOD-002 C4, C5). */
Outcome change_stock(const core::Model &before, const json::Value &args) {
    const auto old = own_copy(before, words(args.member("id")));
    if (!old)
        return core::Refusal{"The project does not use this stock."};
    core::Applied result{before, old->name};
    auto &model = result.model;
    auto changed = *old;
    const auto rough = to_json(entry_of(*old).actual);
    if (!changed.unknown.contains("actual"))
        changed.unknown["actual"] = rough;
    if (is_set(args, "reset"))
        if (const auto library = changed.unknown.find("library"); library != changed.unknown.end()) {
            changed.unknown["actual"] = library->second;
            changed.unknown.erase("library");
        }
    if (const auto *sizes = args.member("actual") ? args.member("actual")->as<json::Object>() : nullptr) {
        std::map<std::string, double, std::less<>> wanted;
        for (const auto &[name, value] : *sizes)
            wanted.emplace(name, *value.as<double>());
        if (auto problem = size_problem(wanted))
            return core::Refusal{*problem};
        changed.unknown.emplace("library", changed.unknown.at("actual")); // the first change keeps what was there
        auto actual = *changed.unknown.at("actual").as<json::Object>();
        for (const auto &[name, value] : wanted)
            actual[name] = {value};
        changed.unknown["actual"] = {std::move(actual)};
        if (json::write(changed.unknown.at("actual")) == json::write(changed.unknown.at("library")))
            changed.unknown.erase("library");
    }
    if (const auto *milling = args.member("milled"))
        if (auto refusal = mill(model, changed, *milling))
            return *refusal;
    const auto now = core::params::with_values(core::params::Names(model), std::make_shared<const core::Source>(std::move(changed)));
    std::vector<std::string> keys;
    core::params::change_stocks(model, [&](const Copy &stock, const std::string &key) {
        if (stock->id != now->id)
            return stock;
        keys.push_back(key);
        return now;
    });
    core::params::settle(model, keys);
    return result;
}

json::Value milled_json(const core::params::Names &names, const core::Source &source, core::Units units) {
    const auto &milling = *core::params::milled(source);
    json::Object result{{"kind", {words(milling.member("kind"))}}, {"formula", {core::params::formula_text(milling)}}};
    const auto size = core::params::milled_size(names, source);
    if (const auto *problem = std::get_if<core::params::Problem>(&size)) {
        result.emplace("problem", json::Value{problem->reason});
    } else {
        const double value = std::get<core::params::Quantity>(size).value;
        result.emplace("value", json::Value{value});
        result.emplace("text", json::Value{length_text(value, units)});
        result.emplace("exact", json::Value{length_text(value, units == core::Units::mm ? units : core::Units::inch_decimals)});
    }
    return {std::move(result)};
}

} // namespace

std::shared_ptr<const core::Source> own_copy(const core::Model &model, std::string_view id) {
    for (const auto &one : core::params::stocks_of(model))
        if (one->id == id)
            return one;
    return nullptr;
}

std::vector<core::Command> commands() {
    std::vector<core::Command> all{{"use_stock", &use_stock}, {"change_stock", &change_stock}};
    for (auto &one : glue_up_commands())
        all.push_back(std::move(one));
    for (auto &one : cut_commands())
        all.push_back(std::move(one));
    for (auto &one : cut_list_commands())
        all.push_back(std::move(one));
    return all;
}

json::Value project_json(const core::Model &model) {
    const auto id_of = [](const Copy &stock) { return stock ? stock->id : std::string(); };
    const core::params::Names names(model);
    json::Array list;
    for (const auto &source : core::params::stocks_of(model)) {
        const auto entry = entry_of(*source);
        Sizes effective;
        for (const auto &[name, member] : {std::pair("thickness", &Sizes::thickness), {"width", &Sizes::width}, {"length", &Sizes::length}})
            if (const auto found = source->values.find(name); found != source->values.end())
                effective.*member = found->second;
        json::Array parts;
        for (const auto &part : model.parts)
            if (part->stock && part->stock->id == source->id)
                parts.push_back({part->id});
        json::Object one{{"id", {source->id}},
                         {"name", {source->name}},
                         {"form", {entry.form}},
                         {"material", {entry.material}},
                         {"sold", {entry.sold}},
                         {"grain", {entry.grain}},
                         {"source", {entry.source}},
                         {"note", {entry.note}},
                         {"actual", to_json(entry.actual)},
                         {"rough", texts(entry.form, entry.actual, model.units)},
                         {"values", to_json(effective)},
                         {"now", texts(entry.form, effective, model.units)},
                         {"parts", {std::move(parts)}},
                         {"stock", core::source_to_json(*source)}};
        if (core::params::milled(*source))
            one.emplace("milled", milled_json(names, *source, model.units));
        if (entry.below) {
            one.emplace("library", to_json(*entry.below));
            one.emplace("was", texts(entry.form, *entry.below, model.units));
        }
        list.push_back({std::move(one)});
    }
    return {json::Object{{"project", {id_of(model.stock)}},
                         {"next", {id_of(model.next_stock)}},
                         {"laid", {id_of(model.laid_stock)}},
                         {"stocks", {std::move(list)}}}};
}

std::vector<core::NamedView> views() {
    std::vector<core::NamedView> all{
        {"stock", [](const core::Session &session, const json::Value &) { return project_json(*session.document().snapshot()); }}};
    for (auto &one : glue_up_views())
        all.push_back(std::move(one));
    for (auto &one : cut_views())
        all.push_back(std::move(one));
    for (auto &one : cut_list_views())
        all.push_back(std::move(one));
    return all;
}

std::vector<core::ApartView> apart_views() {
    auto all = glue_up_apart_views();
    for (auto &one : cut_list_apart_views())
        all.push_back(std::move(one));
    return all;
}

} // namespace stock
