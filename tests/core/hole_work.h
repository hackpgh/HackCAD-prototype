// A block that tests drill holes into, and what its body comes to: for the tests of holes and of their screw sizes.
#pragma once

#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <numbers>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"

namespace holes {

inline constexpr double PI = std::numbers::pi;
inline const std::string TOP = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";

inline double radians(double degrees) { return degrees * PI / 180; }

// A block with its corner in the origin, given commands as a member would, and what its body comes to.
struct Work : commands::Work {
    mutable eval::Cache cache;

    Work(double width, double depth, double height) {
        good(commands::part("Box"));
        good(commands::extrude("part-1", width, depth, height));
    }
    std::string hole(const std::string &settings) {
        return run(commands::make("add_hole", R"({"part":"part-1","face":)" + TOP + "," + settings + "}"));
    }
    eval::BodyReport body() const {
        const auto all = *eval::evaluate(eval::plan_of(model()), {.cache = cache});
        const auto *found = all.body("extrude-1");
        EXPECT_NE(found, nullptr);
        return found ? *found : eval::BodyReport{};
    }
    std::shared_ptr<const eval::Solid> solid() const {
        const auto made = body();
        EXPECT_TRUE(made.up_to_date) << made.failed;
        return made.solid;
    }
    const kernel::Shape &shape() const {
        kept = solid();
        return kept->shape;
    }
    mutable std::shared_ptr<const eval::Solid> kept;
    double volume() const { return kernel::measure(shape())->volume; }
    // How far down from the top (z = height) a line at (x, y) first meets material; nothing when it meets none.
    std::optional<double> material(double x, double y, double height) const {
        const auto along = kernel::crossings(shape(), {x, y, height + 1}, {0, 0, -1});
        EXPECT_TRUE(along);
        if (!along || along->empty())
            return std::nullopt;
        return along->front() - 1;
    }
    // A face of the body by its name.
    std::optional<kernel::Size> face(const std::string &name) const {
        const auto made = body();
        if (!made.solid)
            return std::nullopt;
        for (std::size_t i = 0; i < made.solid->faces.size(); ++i)
            for (const auto &one : made.solid->faces[i])
                if (one == name)
                    return *kernel::size_of(made.solid->shape, kernel::Part::face, static_cast<std::uint32_t>(i + 1));
        ADD_FAILURE() << "no face " << name;
        return std::nullopt;
    }
};

inline double cone(double radius, double angle) { return radius / std::tan(radians(angle / 2)); }

} // namespace holes
