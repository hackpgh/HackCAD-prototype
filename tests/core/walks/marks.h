// The changes of the module marks in the random walk: a flat face is marked as machined and becomes a datum, a frame on a sheet of its
// own stands on it, and all of it goes again, between the steps that other modules take.
#pragma once

#include "drawing.h"
#include "walk.h"

#include "core/drawing/dimensions.h"
#include "core/kernel/anatomy.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace walks {

/** `{"body":...,"face":...}` of the first face of a part that points up or down; the front view shows it as a line. */
inline std::optional<std::string> level_face(const core::Model &model, const std::string &part) {
    const auto bodies = core::drawing::Evaluated::of(model, {});
    for (const auto &one : model.parts)
        for (const auto &feature : one->features) {
            const auto body = one->id == part ? bodies->bodies(feature->id) : nullptr;
            const auto count = body ? kernel::anatomy(body->shape())->faces.size() : 0;
            for (std::uint32_t number = 1; number <= count; ++number) {
                const auto looks = kernel::looks(body->shape(), kernel::Part::face, {number});
                if (looks && looks->front().form == kernel::Form::flat && looks->front().direction && std::abs(looks->front().direction->z) > 0.999)
                    return R"({"body":")" + feature->id + R"(","face":)" + std::to_string(number) + "}";
            }
        }
    return std::nullopt;
}

inline Walk marks() {
    Walk walk{.module = "marks", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    walk.scheduled.emplace_back([](const Step &step) -> std::optional<std::string> {
        static constexpr std::size_t FIRST = 435;
        if (step.number < FIRST || step.number > FIRST + 9)
            return std::nullopt;
        if (step.model.sheets.empty()) {
            const auto part = part_to_draw(step.model);
            return part ? std::optional(sheet_of(*part)) : std::nullopt;
        }
        const auto &sheet = *step.model.sheets.front();
        const auto face = level_face(step.model, sheet.parts.front());
        if (!face)
            return std::nullopt;
        const auto of = R"({"sheet":")" + sheet.id + "\"";
        const auto framed = sheet.frames.empty() ? of : of + R"(,"tolerance":")" + sheet.frames.front().id + "\"";
        switch (step.number - FIRST) {
        case 1:
            return commands::make("mark_machined", R"({"faces":[)" + *face + R"(],"finish":1.6})");
        case 2:
            return commands::make("set_datum", R"({"face":)" + *face + "}");
        case 3:
            return commands::make("add_geometric_tolerance", of + R"(,"face":)" + *face + R"(,"characteristic":"flatness","value":0.05})");
        case 4:
            return sheet.frames.empty() ? std::nullopt : std::optional(commands::make("set_geometric_tolerance", framed + R"(,"value":0.1})"));
        case 5:
            return sheet.frames.empty() ? std::nullopt : std::optional(commands::make("move_geometric_tolerance", framed + R"(,"at":{"x":200,"y":150}})"));
        case 6:
            return sheet.frames.empty() ? std::nullopt : std::optional(commands::make("remove_geometric_tolerance", framed + "}"));
        case 7:
            return step.model.face_marks ? std::optional(commands::make("remove_datum", R"({"mark":)" + json::write(*step.model.face_marks->back().member("id")) + "}")) : std::nullopt;
        case 8:
            return commands::make("unmark_machined", R"({"faces":[)" + *face + "]}");
        case 9:
            return commands::make("delete_sheet", of + "}");
        default:
            return std::nullopt;
        }
    });
    return walk;
}

} // namespace walks
