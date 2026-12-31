// A project that library parts are inserted into, and the parts and places that its tests share.
#pragma once

#include "core/attach/attachment.h"
#include "core/eval/evaluator.h"
#include "core/eval/plan.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"
#include "core/kernel/thread.h"
#include "core/library/insert_commands.h"
#include "core/library/parts_list.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <numbers>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "../command_work.h"
#include "../commands.h"
#include "library_work.h"

namespace insert_work {

using json::Array;
using json::Object;
using json::Value;
using library_work::at;
using library_work::builtin;
using library_work::changed;

inline constexpr double PI = std::numbers::pi;
inline const std::string REGION = "extrude-1/region(line-1,line-2,line-3,line-4)";
inline const std::string TOP = R"({"body":"extrude-1","face":")" + REGION + R"(/end"})";

inline Value text(const std::string &value) { return Value{value}; }
inline Value cut(const std::string &diameter, const std::string &depth, double x = 0, double y = 0) {
    return Value{Object{{"shape", text("cylinder")}, {"diameter", text(diameter)}, {"top", text("0 mm")}, {"depth", text(depth)},
                        {"x", text(std::to_string(x) + " mm")}, {"y", text(std::to_string(y) + " mm")}}};
}

// A stand-in for a NEMA 17 stepper motor: bought, inserted as a footprint unless people choose, its footprint the boss
// (Ø22, 2 deep) and four M3 screws on a 31 mm square.
inline std::string nema17() {
    return changed(builtin("disc-magnet"), [](Value &file) {
        at(file, "id") = text("nema-17");
        at(file, "name") = text("NEMA 17");
        at(file, "sizes") = Value{Array{Value{Object{{"name", text("NEMA 17")},
                                                     {"values", Value{Object{{"outside", text("42.3 mm")}, {"h", text("40 mm")}}}}}}}};
        at(file, "footprint") = Value{Array{cut("22 mm", "2 mm"), cut("3.4 mm", "10 mm", 15.5, 15.5), cut("3.4 mm", "10 mm", -15.5, 15.5),
                                            cut("3.4 mm", "10 mm", -15.5, -15.5), cut("3.4 mm", "10 mm", 15.5, -15.5)}};
        auto &metadata = at(file, "metadata");
        at(metadata, "bom") = text("NEMA 17 stepper motor");
        at(metadata, "mode") = text("footprint");
        at(metadata, "bought") = Value{true};
    });
}

// A printed gear on an 8 mm shaft: its footprint is the bore, as deep as the gear.
inline std::string gear() {
    return changed(builtin("ball-bearing-608"), [](Value &file) {
        at(file, "id") = text("gear");
        at(file, "name") = text("Gear");
        at(file, "footprint") = Value{Array{cut("bore", "h")}};
        at(at(file, "metadata"), "bom") = text("Gear");
        at(at(file, "metadata"), "bought") = Value{false};
    });
}

// A 2040 rail: only its length is open; its width is locked.
inline std::string rail() {
    return changed(builtin("hex-standoff"), [](Value &file) {
        at(file, "id") = text("rail-2040");
        at(file, "name") = text("2040 rail");
        at(file, "exposed") = Value{Array{text("length")}};
        at(file, "sizes") = Value{Array{Value{Object{{"name", text("2040")}, {"values", Value{Object{{"s", text("20 mm")}, {"length", text("600 mm")}}}}}}}};
    });
}

inline std::string file_text(const library::Part &part) { return part.text; }

// A project that parts are inserted into, and what its bodies come to.
struct Work : commands::Work {
    mutable eval::Cache cache;

    std::string insert(const std::string &file, const std::string &more = "") {
        return run(commands::make("insert_part", R"({"file":)" + json::write(text(file)) + (more.empty() ? "" : "," + more) + "}"));
    }
    std::string edit(const std::string &feature, const std::string &more) {
        return run(commands::make("edit_part", R"({"feature":")" + feature + "\"," + more + "}"));
    }
    eval::BodyReport body(const std::string &id) const {
        const auto all = *eval::evaluate(eval::plan_of(model()), {.cache = cache});
        const auto *found = all.body(id);
        EXPECT_NE(found, nullptr) << id;
        return found ? *found : eval::BodyReport{};
    }
    kernel::Shape shape(const std::string &id) const {
        const auto made = body(id);
        if (!made.up_to_date || !made.solid) {
            std::string why = id + " is not built: " + made.failed;
            for (const auto &step : made.steps)
                if (step.failure)
                    why += ": " + step.failure->reason;
            throw std::runtime_error(why);
        }
        return made.solid->shape;
    }
    kernel::Measures measures(const std::string &id) const { return library_work::measures(shape(id)); }
    // How far a line straight down at (x, y) from the height `from` goes before it meets the body; nothing when it meets none.
    std::optional<double> first_material(const std::string &id, double x, double y, double from) const {
        const auto along = kernel::crossings(shape(id), {x, y, from}, {0, 0, -1});
        EXPECT_TRUE(along);
        if (!along || along->empty())
            return std::nullopt;
        return along->front();
    }
    // The region of a sketch with one closed shape.
    std::string region(const std::string &id) const {
        const auto read = sketch::from_json(core::attach::feature_of(model(), id)->params);
        return sketch::regions(std::get<sketch::Sketch>(read)).list.front().name;
    }
    std::vector<std::string> footprints() const {
        std::vector<std::string> found;
        for (const auto &part : model().parts)
            for (const auto &feature : part->features)
                if (feature->type == "footprint")
                    found.push_back(feature->id);
        return found;
    }
    std::string step_name() const {
        const auto step = document.next_step(true);
        return step ? step->name : std::string();
    }
};

// A bracket 80 x 80 x 6 in part-1, its top on z = 6.
inline void bracket(Work &work, double thickness = 6) {
    work.good(commands::part("Bracket"));
    work.good(commands::extrude("part-1", 80, 80, thickness));
}

inline std::string hole(double diameter, const std::string &positions) {
    return commands::make("add_hole", R"({"part":"part-1","face":{"feature":"extrude-1","path":")" + REGION +
                                          R"(/end"},"kind":"simple","size":"custom","diameter":)" + std::to_string(diameter) +
                                          R"(,"through":true,"positions":[)" + positions + "]}");
}

inline double count_of(const Value &list, const std::string &part) {
    for (const auto &row : *list.member("rows")->as<Array>())
        if (*row.member("part")->as<std::string>() == part)
            return *row.member("count")->as<double>();
    return 0;
}

// The rows of a part, with its counts, processes, lengths and changed settings, as the parts list has them.
struct Listed {
    double count = 0, length = 0;
    std::string process, settings;
};
inline std::vector<Listed> listed(const Work &work, const std::string &part) {
    std::vector<Listed> found;
    const auto list = core::library_commands::parts_list(work.model());
    for (const auto &row : *list.member("rows")->as<Array>())
        if (*row.member("part")->as<std::string>() == part) {
            const auto *length = row.member("length"), *settings = row.member("settings");
            found.push_back({*row.member("count")->as<double>(), length && length->as<double>() ? *length->as<double>() : 0,
                             *row.member("process")->as<std::string>(), settings ? json::write(*settings) : std::string()});
        }
    return found;
}

inline std::string place(double x, double y, double z) { return R"("at":[1,0,0,0,1,0,0,0,1,)" + std::to_string(x) + "," + std::to_string(y) + "," + std::to_string(z) + "]"; }

} // namespace insert_work
