// The changes of the module drawing in the random walk: after step 300 a sheet of a part, a view of it moved and set, a cell of its
// title block typed over, dimensions added, moved, given an edge again and removed, a section and a detail taken from its front, the
// suggestion of a section put away, a view removed, and later a hole, a second sheet of its part, a hole table added, moved, given
// another point 0,0 and removed, and the sheet deleted, each in the place of a change of a type the walk has made already.
#pragma once

#include "core/document.h"
#include "core/drawing/dimension.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include "walk.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>

namespace walks {

/** What a view gives for a sheet. */
inline json::Value of_sheet(const core::Model &model, const std::string &sheet, const std::string &view) {
    return core::apart_views().at(view)(model, *json::parse(R"({"sheet":")" + sheet + R"("})"), {});
}

/** What the first line or point (`form`) that a view of a sheet shows is of, or nothing when it shows none. */
inline std::optional<std::string> first_seen(const core::Model &model, const std::string &sheet, const std::string &name, const std::string &form) {
    const auto seen = of_sheet(model, sheet, "sheet_edges");
    for (const auto &view : *seen.member("views")->as<json::Array>())
        if (*view.member("view")->as<std::string>() == name)
            for (const auto &item : *view.member("items")->as<json::Array>())
                if (*item.member("form")->as<std::string>() == form)
                    return json::write(*item.member("of"));
    return std::nullopt;
}

/** A dimension on the first straight edge that the front view of a sheet shows, or nothing when it shows none. */
inline std::optional<std::string> dimension_of_front(const core::Model &model, const std::string &sheet) {
    const auto of = first_seen(model, sheet, "front", "line");
    if (!of)
        return std::nullopt;
    return commands::make("add_dimension", R"({"sheet":")" + sheet + R"(","view":"front","of":[)" + *of + R"(],"at":{"x":130,"y":60}})");
}

/** A sheet of a part with the views front, top and right. */
inline std::string sheet_of(const std::string &part) {
    return commands::make("add_sheet", R"({"parts":[")" + part +
                                           R"("],"size":"A3","projection":"third","layout":"plain","scale":0.5,)"
                                           R"("views":[{"kind":"front","x":120,"y":90},{"kind":"top","x":120,"y":200},)"
                                           R"({"kind":"right","x":250,"y":90}],"date":"2026-12-22"})");
}

inline std::string hole_table_of(const std::string &sheet) {
    return commands::make("add_hole_table", R"({"sheet":")" + sheet + R"(","view":"top","date":"2026-12-25"})");
}

/** A hole through a part whose top view then shows it, or nothing when there is no such part. */
inline std::optional<std::string> hole_to_draw(const core::Model &model) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (feature->type != "extrude" || feature->params.contains("sketch"))
                continue;
            const auto hole = commands::make("add_hole", R"({"part":")" + part->id + R"(","kind":"tapped","size":"M3","face":{"feature":")" + feature->id +
                                                             R"(","path":")" + feature->id + R"(/region(line-1,line-2,line-3,line-4)/end"},"through":true,)"
                                                             R"("positions":[{"x":3,"y":3.5}]})");
            core::Document probe(model);
            const auto runs = [&](const std::string &command) { return std::holds_alternative<std::uint64_t>(probe.execute(command)); };
            if (runs(hole) && runs(sheet_of(part->id)) && runs(hole_table_of(probe.snapshot()->sheets.back()->id)))
                return hole;
        }
    return std::nullopt;
}

/** A part whose front view shows an edge to dimension, or nothing when there is none. */
inline std::optional<std::string> part_to_draw(const core::Model &model) {
    auto probe = model;
    for (const auto &part : model.parts) {
        core::drawing::Sheet sheet;
        sheet.id = "probe";
        sheet.parts = {part->id};
        sheet.views.emplace_back().kind = "front";
        probe.sheets = {std::make_shared<const core::drawing::Sheet>(std::move(sheet))};
        if (dimension_of_front(probe, "probe"))
            return part->id;
    }
    return std::nullopt;
}

/** The first size of the model that an import would place, or nothing when it would place none. */
inline std::optional<std::string> first_import(const core::Model &model, const std::string &sheet) {
    const auto plan = of_sheet(model, sheet, "import_plan");
    const auto &dimensions = *plan.member("dimensions")->as<json::Array>();
    if (dimensions.empty())
        return std::nullopt;
    return commands::make("add_dimensions", R"({"sheet":")" + sheet + R"(","dimensions":[)" + json::write(dimensions.front()) + "]}");
}

inline Walk drawing() {
    Walk walk{.module = "drawing", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    const auto done = std::make_shared<std::size_t>(0);
    const auto with_hole = std::make_shared<std::string>();
    walk.waiting.emplace_back([done, with_hole](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        if (*done == 20 || step.number <= 300 || !step.types.count(*json::parse(chosen)->member("type")->as<std::string>()))
            return std::nullopt;
        if (*done == 0) {
            const auto part = part_to_draw(step.model);
            *done += part ? 1 : 0;
            return part ? std::optional(sheet_of(*part)) : std::nullopt;
        }
        if (*done == 13) {
            auto hole = hole_to_draw(step.model);
            if (hole) {
                ++*done;
                *with_hole = *json::parse(*hole)->member("args")->member("part")->as<std::string>();
            }
            return hole;
        }
        if (*done == 14) {
            ++*done;
            return sheet_of(*with_hole);
        }
        if (step.model.sheets.empty())
            return std::nullopt;
        const auto &front = *step.model.sheets.front();
        const auto &sheet = front.id;
        const auto of_dimension = [&](const std::string &type, const std::string &more) {
            return commands::make(type, R"({"sheet":")" + sheet + R"(","dimension":")" + front.dimensions.front().id + "\"" + more + "}");
        };
        if (*done == 4 || *done == 5) {
            auto dimension = *done == 4 ? dimension_of_front(step.model, sheet) : first_import(step.model, sheet);
            *done += dimension ? 1 : 0;
            return dimension;
        }
        if (*done >= 6 && *done <= 8 && front.dimensions.empty())
            return std::nullopt;
        ++*done;
        if (*done == 2)
            return commands::make("move_view", R"({"sheet":")" + sheet + R"(","view":"front","x":130,"y":100})");
        if (*done == 3)
            return commands::make("set_view", R"({"sheet":")" + sheet + R"(","view":"right","hidden":false,"smooth":true})");
        if (*done == 4)
            return commands::make("set_title_cell", R"({"sheet":")" + sheet + R"(","cell":"material","text":"Oak"})");
        if (*done == 7)
            return of_dimension("move_dimension", R"(,"at":{"x":125,"y":55})");
        if (*done == 8)
            return of_dimension("repair_dimension", R"(,"of":[)" + json::write(core::drawing::to_json(front.dimensions.front().of.front())) + "]");
        if (*done == 9)
            return of_dimension("remove_dimension", "");
        if (*done == 10)
            return commands::make("add_section", R"({"sheet":")" + sheet + R"(","view":"front","from":{"x":100,"y":100},"to":{"x":160,"y":100},"at":{"x":130,"y":40}})");
        if (*done == 11)
            return commands::make("add_detail", R"({"sheet":")" + sheet + R"(","view":"front","centre":{"x":130,"y":100},"radius":300,"at":{"x":300,"y":200}})");
        if (*done == 12)
            return commands::make("hide_depth_hint", R"({"sheet":")" + sheet + R"("})");
        if (*done == 13)
            return commands::make("remove_view", R"({"sheet":")" + sheet + R"(","view":"right"})");
        const auto &last = step.model.sheets.back()->id;
        const auto of_table = [&](const std::string &type, const std::string &more) {
            return commands::make(type, R"({"sheet":")" + last + R"(","table":")" + step.model.sheets.back()->hole_tables.front().id + "\"" + more + "}");
        };
        if (*done == 16)
            return hole_table_of(last);
        if (*done == 17)
            return of_table("move_hole_table", R"(,"at":{"x":300,"y":250})");
        if (*done == 18)
            return of_table("set_hole_origin", R"(,"of":)" + first_seen(step.model, last, "top", "point").value());
        if (*done == 19)
            return of_table("remove_hole_table", "");
        return commands::make("delete_sheet", R"({"sheet":")" + last + R"("})");
    });
    return walk;
}

} // namespace walks
