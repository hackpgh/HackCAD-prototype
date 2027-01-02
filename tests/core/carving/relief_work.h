/**
 * @file
 * A document for the tests of reliefs from depth pictures (R-CAM-031, R-CAM-032).
 */
#pragma once

#include "pictures.h"

#include "core/carving/depths.h"
#include "core/eval/evaluator.h"
#include "core/files.h"
#include "core/json.h"
#include "core/kernel/inside.h"
#include "core/schema.h"

#include <algorithm>
#include <optional>
#include <string>
#include <variant>

#include "core/pattern_work.h"
#include "core/temporary.h"

namespace reliefs {

using pictures::Depths;

/** A number from the step's `about`. */
inline double told(const eval::Solid &solid, const std::string &name) { return *json::parse(solid.about)->member("carving")->member(name)->as<double>(); }

struct Bench : pattern_work::Work {
    /** Gives the relief of a picture; `more` are further arguments, with a comma in front. */
    std::string add(const Depths &depths, const std::string &more) {
        return command("add_carved_relief", R"({"depths":)" + json::write(json::Value{core::carving::kept_text(depths)}) + more + "}");
    }
    std::string edit(const std::string &more, const std::string &id = "carved_relief-1") { return command("edit_carved_relief", R"({"feature":")" + id + "\"," + more + "}"); }

    /** How high the body is at a place. */
    double top(double x, double y, const std::string &id = "carved_relief-1") const {
        const auto found = along(id, {x, y, 1000}, {0, 0, -1});
        EXPECT_FALSE(found.empty()) << "nothing at " << x << ", " << y;
        return found.empty() ? -1e9 : 1000 - found.front();
    }
    double told_of(const std::string &name, const std::string &id = "carved_relief-1") const {
        const auto made = body(id);
        EXPECT_TRUE(made.solid) << reason(id);
        return made.solid ? told(*made.solid, name) : -1e9;
    }

    /** Why a step of a body fails; empty when none does. */
    std::string reason(const std::string &id) const {
        const auto results = all();
        for (const auto &step : results.body(id)->steps)
            if (step.failure)
                return kernel::name(step.failure->error) + std::string(" ") + step.failure->reason;
        return "";
    }
    std::string name_of_first() const { return model().parts[0]->features[0]->name; }

    void expect_sound(const std::string &id) const {
        const auto made = body(id);
        ASSERT_TRUE(made.solid) << made.failed << ": " << reason(id);
        ASSERT_TRUE(made.up_to_date) << made.failed;
        const auto checked = kernel::checked(made.solid->shape.content().shape);
        EXPECT_TRUE(checked) << checked.failure().reason;
        EXPECT_EQ(kernel::measure(made.solid->shape)->solids, 1);
        EXPECT_EQ(made.solid->faces.size(), static_cast<std::size_t>(kernel::measure(made.solid->shape)->faces));
        for (const auto &names : made.solid->faces)
            EXPECT_FALSE(names.empty());
    }
    /** The same project from its file. */
    void reopen() {
        const Temporary folder;
        const auto path = folder.path("a.hackcad");
        ASSERT_FALSE(core::save(core::pack(model(), nullptr), path));
        auto opened = core::open(path);
        ASSERT_TRUE(std::holds_alternative<core::Project>(opened));
        cache.clear();
        document.~Document();
        new (&document) core::Document(std::move(std::get<core::Project>(opened).model), core::builtin_commands());
    }
};

} // namespace reliefs
