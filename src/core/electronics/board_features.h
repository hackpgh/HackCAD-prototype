/**
 * @file
 * The steps of a project that belong to a milled board (R-ELEC-011 C2): `board`, and `board_component` for each part on it.
 */
#pragma once

#include "core/model.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>

namespace core::electronics {

/** Whether a feature is of a type and belongs to a layout, and to a part on it when one is named. */
inline bool belongs(const Feature &feature, std::string_view type, std::string_view layout, std::string_view part = {}) {
    const auto is = [&](const char *name, std::string_view wanted) {
        const auto found = feature.params.find(name);
        const auto *text = found == feature.params.end() ? nullptr : found->second.as<std::string>();
        return text && *text == wanted;
    };
    return feature.type == type && is("layout", layout) && (part.empty() || is("part", part));
}

/** The part that a milled board is; null for a board with holes, which is no part of the model. */
inline const core::Part *part_of_board(const Model &model, std::string_view layout) {
    for (const auto &part : model.parts)
        if (std::any_of(part->features.begin(), part->features.end(), [&](const auto &feature) { return belongs(*feature, "board", layout); }))
            return part.get();
    return nullptr;
}

template <typename Wanted> bool has_feature(const Model &model, Wanted wanted) {
    return std::any_of(model.parts.begin(), model.parts.end(), [&](const auto &part) {
        return std::any_of(part->features.begin(), part->features.end(), [&](const auto &feature) { return wanted(*feature); });
    });
}

/** Deletes the features that `wanted` takes; the rollback bar stays after the same step (R-HIST-008 C3). */
template <typename Wanted> void erase_features(Model &model, Wanted wanted) {
    for (auto &part : model.parts) {
        if (std::none_of(part->features.begin(), part->features.end(), [&](const auto &feature) { return wanted(*feature); }))
            continue;
        project_commands::replace(part, [&](core::Part &changed) {
            for (std::size_t i = changed.features.size(); i-- > 0;)
                if (wanted(*changed.features[i])) {
                    changed.features.erase(changed.features.begin() + static_cast<std::ptrdiff_t>(i));
                    if (changed.marker && i < *changed.marker)
                        --*changed.marker;
                }
            if (changed.marker && *changed.marker >= changed.features.size())
                changed.marker.reset();
        });
    }
}

} // namespace core::electronics
