// A document for the tests of patterns, mirrors and combined bodies (R-FEAT-018 to R-FEAT-020, R-FEAT-035): blocks drawn
// where they are wanted, given commands as a member would, and what their bodies come to.
#pragma once

#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/kernel/kernel.h"
#include "core/kernel/thread.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <sstream>
#include <variant>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"

namespace pattern_work {

inline std::string number(double value) {
    std::ostringstream text;
    text.precision(12);
    text << value;
    return text.str();
}

struct Work : commands::Work {
    mutable eval::Cache cache;
    int sketches = 0, extrudes = 0;

    Work() { good(commands::part("Part")); }

    // A block from (x, y) to (x + width, y + depth) in a sketch on a plane (`top`, `front` or `right`) at an offset,
    // `height` along its normal (a number or a formula in quotes); joined to a body, or a body of its own. Gives the ID of
    // its extrude.
    std::string block(double x, double y, double width, double depth, const std::string &height, const std::string &plane = "top",
                      double offset = 0, const std::string &body = "") {
        const auto corner = [](double u, double v) { return "[" + number(u) + "," + number(v) + "]"; };
        const auto line = [&](int n, double u0, double v0, double u1, double v1) {
            return R"({"id":"line-)" + std::to_string(n) + R"(","kind":"line","start":)" + corner(u0, v0) + R"(,"end":)" +
                   corner(u1, v1) + "}";
        };
        good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":")" + plane + R"(","offset":)" + number(offset) +
                                              R"(},"entities":[)" + line(1, x, y, x + width, y) + "," +
                                              line(2, x + width, y, x + width, y + depth) + "," +
                                              line(3, x + width, y + depth, x, y + depth) + "," + line(4, x, y + depth, x, y) +
                                              R"(],"constraints":[]})"));
        const auto sketch = "sketch-" + std::to_string(++sketches);
        good(commands::make("add_extrude", R"({"part":"part-1","sketch":")" + sketch +
                                               R"(","regions":["line-1+line-2+line-3+line-4"],"distance":)" + height +
                                               (body.empty() ? std::string() : R"(,"operation":"join","body":")" + body + "\"") + "}"));
        return "extrude-" + std::to_string(++extrudes);
    }
    // A block from the origin with rounded corners in a sketch on the top plane; gives the ID of its extrude.
    std::string rounded(double width, double depth, double height, double corner) {
        const auto at = [](double u, double v) { return "[" + number(u) + "," + number(v) + "]"; };
        const auto line = [&](int n, double u0, double v0, double u1, double v1) {
            return R"({"id":"line-)" + std::to_string(n) + R"(","kind":"line","start":)" + at(u0, v0) + R"(,"end":)" + at(u1, v1) + "}";
        };
        const auto sketch = "sketch-" + std::to_string(++sketches);
        good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" +
                                              line(1, 0, 0, width, 0) + "," + line(2, width, 0, width, depth) + "," +
                                              line(3, width, depth, 0, depth) + "," + line(4, 0, depth, 0, 0) + R"(],"constraints":[]})"));
        if (corner > 0)
            good(commands::make("set_corners", R"({"feature":")" + sketch + R"(","entity":"line-1","preset":"each","value":)" +
                                                   number(corner) + "}"));
        good(commands::make("add_extrude", R"({"part":"part-1","sketch":")" + sketch + R"(","regions":[")" + region(sketch) +
                                               R"("],"distance":)" + number(height) + "}"));
        return "extrude-" + std::to_string(++extrudes);
    }

    // The name of the first region of a sketch.
    std::string region(const std::string &sketch) const {
        for (const auto &feature : model().parts[0]->features)
            if (feature->id == sketch) {
                const auto read = sketch::from_json(feature->params);
                const auto regions = sketch::regions(std::get<sketch::Sketch>(read)).list;
                return regions.empty() ? std::string() : regions[0].name;
            }
        return {};
    }

    // A face of a block by its role, such as `end`.
    static std::string face(const std::string &extrude, const std::string &role = "end") {
        return R"({"feature":")" + extrude + R"(","path":")" + extrude + "/region(line-1,line-2,line-3,line-4)/" + role + R"("})";
    }
    std::string parameter(const std::string &name, const std::string &formula) {
        return run(commands::make("add_parameter", R"({"name":")" + name + R"(","formula":")" + formula + R"("})"));
    }
    std::string set_parameter(const std::string &id, const std::string &formula) {
        return run(commands::make("edit_parameter", R"({"parameter":")" + id + R"(","formula":")" + formula + R"("})"));
    }
    std::string command(const std::string &type, const std::string &args) { return run(commands::make(type, args)); }

    eval::Results all() const { return *eval::evaluate(eval::plan_of(model()), {.cache = cache}); }
    eval::BodyReport body(const std::string &id) const {
        const auto every = all();
        const auto *found = every.body(id);
        EXPECT_NE(found, nullptr) << "no body " << id;
        return found ? *found : eval::BodyReport{};
    }
    // The report of a step of a body.
    eval::StepReport step(const std::string &body_id, const std::string &step_id) const {
        for (const auto &one : body(body_id).steps)
            if (one.id == step_id)
                return one;
        ADD_FAILURE() << "no step " << step_id;
        return {};
    }
    // The error of a step that failed, by its code; empty when it did not.
    std::string error(const std::string &body_id, const std::string &step_id) const {
        const auto report = step(body_id, step_id);
        return report.failure ? kernel::name(report.failure->error) : "";
    }
    kernel::Measures measures(const std::string &id) const {
        const auto made = body(id);
        EXPECT_TRUE(made.up_to_date) << made.failed;
        if (!made.solid)
            return {};
        const auto measured = kernel::measure(made.solid->shape);
        EXPECT_TRUE(measured);
        return measured ? *measured : kernel::Measures{};
    }
    // Where a straight line from a point enters or leaves the body.
    std::vector<double> along(const std::string &id, const kernel::Vec3 &from, const kernel::Vec3 &direction) const {
        const auto made = body(id);
        if (!made.solid)
            return {};
        const auto found = kernel::crossings(made.solid->shape, from, direction);
        EXPECT_TRUE(found);
        return found ? *found : std::vector<double>{};
    }
    // Whether a vertical line through (x, y) from above meets material of a body.
    bool solid_at(const std::string &id, double x, double y) const { return !along(id, {x, y, 1000}, {0, 0, -1}).empty(); }
};

} // namespace pattern_work
