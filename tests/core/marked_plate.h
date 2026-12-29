// How to find faces of the plate of marked_plate_commands.h by what they look like, to mark them, and to read the marks.
#pragma once

#include "core/drawing/dimensions.h"
#include "core/json.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/measure.h"
#include "core/marks/commands.h"
#include "core/session.h"

#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "marked_plate_commands.h"
#include "params_fixtures.h"

namespace marked {

/** `{"body":...,"face":...}` of the face of a form whose middle is at a place; for a round face only its radius counts. */
inline std::string face(const core::Model &model, kernel::Form form, const kernel::Vec3 &at, double radius = 0, const std::string &body = "extrude-1") {
    const auto bodies = core::drawing::Evaluated::of(model, {});
    const auto shape = bodies->bodies(body);
    if (!shape) {
        ADD_FAILURE() << "no body " << body;
        return "{}";
    }
    const auto count = kernel::anatomy(shape->shape())->faces.size();
    for (std::uint32_t number = 1; number <= count; ++number) {
        const auto size = kernel::size_of(shape->shape(), kernel::Part::face, number);
        const auto close = [](double a, double b) { return std::abs(a - b) < 0.01; };
        if (size && size->form == form && (radius > 0 ? close(size->radius.value_or(0), radius) : close(size->at.x, at.x) && close(size->at.y, at.y) && close(size->at.z, at.z)))
            return R"({"body":")" + body + R"(","face":)" + std::to_string(number) + "}";
    }
    ADD_FAILURE() << "no such face at " << at.x << " " << at.y << " " << at.z;
    return "{}";
}
inline std::string flat(const core::Model &model, double x, double y, double z) { return face(model, kernel::Form::flat, {x, y, z}); }
inline std::string bore(const core::Model &model) { return face(model, kernel::Form::cylinder, {}, 11); }

inline std::string mark(const std::vector<std::string> &faces, const std::string &more = "") {
    std::string list;
    for (const auto &one : faces)
        list += (list.empty() ? "" : ",") + one;
    return commands::make("mark_machined", R"({"faces":[)" + list + "]" + more + "}");
}
inline std::string datum(const std::string &face, const std::string &more = "") { return commands::make("set_datum", R"({"face":)" + face + more + "}"); }

/** What the view `machined_faces` says, which must fit the schema. */
inline json::Value marks(const core::Model &model) {
    const auto result = core::apart_views().at("machined_faces")(model, *json::parse("{}"), {});
    EXPECT_EQ(schema::check(result, *schema::definition("view:machined_faces")).value_or(""), "") << json::write(result);
    return result;
}
inline std::string text(const json::Value &value, const std::string &name) { return *value.member(name)->as<std::string>(); }

/** The machined faces as `Ra 3.2 ok 1`: the finish, the state and how many faces it has now. */
inline std::vector<std::string> machined(const core::Model &model) {
    std::vector<std::string> all;
    const auto read = marks(model);
    for (const auto &one : *read.member("faces")->as<json::Array>())
        if (!text(one, "text").empty())
            all.push_back(text(one, "text") + " " + text(one, "state") + " " + std::to_string(one.member("faces")->as<json::Array>()->size()));
    return all;
}

inline double volume(const core::Model &model, const std::string &body = "extrude-1") {
    const auto bodies = core::drawing::Evaluated::of(model, {});
    return kernel::measure(bodies->bodies(body)->shape())->volume;
}

} // namespace marked
