// The changes of the module tolerance in the random walk: a tolerance for the first size that can have one, and one for a dimension
// on a sheet of its own, which goes again, between the steps that other modules take.
#pragma once

#include "drawing.h"
#include "walk.h"

#include "core/tolerance/commands.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <variant>

namespace walks {

/** The arguments `feature` and `field` of the first distance of a body that can have a tolerance, open for more. */
inline std::optional<std::string> size_for_tolerance(const core::Model &model) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->params.contains("distance") && std::holds_alternative<core::tolerance::Sized>(core::tolerance::sized(model, feature->id, "distance")))
                return R"({"feature":")" + feature->id + R"(","field":"distance")";
    return std::nullopt;
}

/** A tolerance for the first dimension of `sheet`. */
inline std::string sheet_tolerance(const core::drawing::Sheet &sheet) {
    return commands::make("set_sheet_tolerance", R"({"sheet":")" + sheet.id + R"(","dimension":")" + sheet.dimensions.front().id + R"(","type":"plusMinus","upper":"0.1"})");
}

inline Walk tolerance() {
    Walk walk{.module = "tolerance", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        // Four steps do after the first; the others are spare, for a change of another module that waits may take the place of one.
        static constexpr std::array<std::size_t, 14> STEPS = {429, 431, 432, 433, 434, 435, 446, 447, 448, 530, 531, 532, 533, 534};
        const auto at = std::find(STEPS.begin(), STEPS.end(), step.number);
        if (at == STEPS.end())
            return std::nullopt;
        if (at == STEPS.begin()) {
            const auto size = size_for_tolerance(step.model);
            return size ? std::optional(commands::make("set_tolerance", *size + R"(,"type":"deviations","upper":"0.02","lower":"-0.01"})")) : std::nullopt;
        }
        const bool is_done = step.types.count("set_sheet_tolerance") > 0;
        if (step.model.sheets.empty()) {
            if (is_done)
                return std::nullopt;
            const auto part = part_to_draw(step.model);
            return part ? std::optional(sheet_of(*part)) : std::nullopt;
        }
        const auto &sheet = *step.model.sheets.front();
        if (is_done && (sheet.dimensions.empty() || !sheet.dimensions.front().last.tolerance))
            return std::nullopt; // the sheet of another module
        if (sheet.dimensions.empty())
            return dimension_of_front(step.model, sheet.id);
        if (!sheet.dimensions.front().last.tolerance)
            return sheet_tolerance(sheet);
        return commands::make("delete_sheet", R"({"sheet":")" + sheet.id + R"("})");
    });
    // Other walks can take those steps: the first sheet that the walk of the module drawing gives a dimension gets its tolerance at once.
    walk.waiting.emplace_back([](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (step.types.count("set_sheet_tolerance") || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()) || step.model.sheets.empty() ||
            step.model.sheets.front()->dimensions.empty())
            return std::nullopt;
        return sheet_tolerance(*step.model.sheets.front());
    });
    return walk;
}

} // namespace walks
