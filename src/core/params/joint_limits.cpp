#include "core/params/joint_limits.h"

#include "core/assembly/mate.h"
#include "core/assembly/solver.h"
#include "core/params/names.h"
#include "core/params/parameters.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {

std::vector<LimitFormula> limit_formulas(const Model &model) {
    std::vector<LimitFormula> result;
    for (const auto &mate : model.mates) {
        const auto &names = assembly::solver::freedoms(mate->type);
        for (std::size_t i = 0; i < names.size(); ++i)
            for (const bool highest : {false, true})
                if (const auto &limit = highest ? mate->limits[i].highest : mate->limits[i].lowest; limit && limit->formula)
                    result.push_back({mate, i, highest, *limit->formula, assembly::solver::is_turn(names[i]) ? Kind::angle : Kind::length,
                                      std::string(names[i]) + (highest ? ".highest" : ".lowest"), highest ? "highest limit" : "lowest limit"});
    }
    return result;
}

void change_limits(Model &model, const std::function<std::optional<json::Value>(const json::Value &)> &change) {
    for (auto &mate : model.mates) {
        std::optional<assembly::Mate> copy;
        for (std::size_t i = 0; i < mate->limits.size(); ++i)
            for (const auto end : {&assembly::Limits::lowest, &assembly::Limits::highest}) {
                const auto &limit = mate->limits[i].*end;
                auto formula = limit && limit->formula ? change(*limit->formula) : std::nullopt;
                if (!formula)
                    continue;
                if (!copy)
                    copy = *mate;
                (copy->limits[i].*end)->formula = std::move(formula);
            }
        if (copy)
            mate = std::make_shared<const assembly::Mate>(std::move(*copy));
    }
}

void settle_limits(Model &model, const Names &names, const std::set<std::string, std::less<>> &ids) {
    for (auto &mate : model.mates) {
        const auto &freedoms = assembly::solver::freedoms(mate->type);
        auto copy = *mate;
        bool changed = false;
        for (std::size_t i = 0; i < freedoms.size(); ++i) {
            auto limits = mate->limits[i];
            const auto kind = assembly::solver::is_turn(freedoms[i]) ? Kind::angle : Kind::length;
            for (auto *limit : {&limits.lowest, &limits.highest}) {
                if (!*limit || !(*limit)->formula)
                    continue;
                const auto used = names.meanings(formula_text(*(*limit)->formula), PROJECT);
                if (std::ranges::none_of(used, [&](const auto &id) { return is_among(ids, id); }))
                    continue;
                const auto result = field_value(names, PROJECT, *(*limit)->formula, kind);
                if (const auto *size = std::get_if<Quantity>(&result))
                    (*limit)->value = size->value;
            }
            if (limits.lowest && limits.highest && limits.lowest->value > limits.highest->value)
                continue;
            const auto differs = [](const auto &a, const auto &b) { return a && a->value != b->value; };
            changed = changed || differs(limits.lowest, mate->limits[i].lowest) || differs(limits.highest, mate->limits[i].highest);
            copy.limits[i] = std::move(limits);
        }
        if (changed)
            mate = std::make_shared<const assembly::Mate>(std::move(copy));
    }
}

} // namespace core::params
