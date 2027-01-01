// Lift-top mechanisms of the library with what they lift and what carries them, for the tests of their springs (R-MOT-015).
#pragma once

#include "core/assembly/assembly.h"
#include "core/assembly/placed_parts.h"
#include "core/json.h"
#include "core/library/part.h"
#include "core/library/spring.h"

#include <algorithm>
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>

#include "../library/library_work.h"
#include "../placing_work.h"

namespace lift_work {

using mate_work::in_quotes;
using mate_work::shifted;
using mate_work::turned;
using placing_work::number_of;
using placing_work::text_of;

inline constexpr double LB = library::KG_PER_LB;
inline const std::string HEAVY = "lift-top-mechanism", LIGHT = "lift-top-mechanism-light";

/** A file of the library as commands take it. */
inline std::string library_file(const std::string &file) { return R"({"file":)" + json::write(json::Value{file}) + "}"; }
/** A mechanism of the library with something else said of its springs. */
inline std::string changed_spring(const std::string &id, const std::string &member, json::Value value) {
    return library_work::changed(library_work::builtin(id), [&](json::Value &file) { library_work::at(library_work::at(file, "spring"), member) = std::move(value); });
}

struct Bench : placing_work::Bench {
    using placing_work::Bench::Bench;

    std::string apron, one, other, panel, panel_part;

    /** Places a library part from its file. */
    std::string from_shelf(const std::string &file, const std::string &at = shifted(0, 0, 0), const std::string &into = {}) {
        act("insert_instance", R"({"library":)" + library_file(file) + R"(,"at":)" + at + (into.empty() ? "" : R"(,"into":)" + in_quotes(into)) + "}");
        return model().instances.back()->id;
    }
    /** The flat face of a placed part that is farthest in a direction of its own, as a joint takes it. */
    std::string face(const std::string &instance, const kernel::Vec3 &way) const {
        const auto now = model();
        const auto placed = assembly::placed_parts(now, [] { return false; });
        std::uint32_t best = 0;
        double farthest = -1e9;
        const assembly::PlacedBody *owner = nullptr;
        for (const auto &body : placed->bodies) {
            if (body.path != instance)
                continue;
            for (const auto &triangle : body.mesh->triangles) {
                const auto &point = body.mesh->points[triangle.points[0]];
                const double along = point.position.x * way.x + point.position.y * way.y + point.position.z * way.z;
                const double faces = point.normal.x * way.x + point.normal.y * way.y + point.normal.z * way.z;
                if (faces > 0.9999 && along > farthest + 1e-6) {
                    farthest = along;
                    best = triangle.face;
                    owner = &body;
                }
            }
        }
        if (!owner)
            throw std::runtime_error("no such face on " + instance);
        std::string path;
        for (const auto &name : owner->solid->faces[best - 1])
            path += (path.empty() ? "" : "+") + name;
        return R"({"place":)" + in_quotes(instance) + R"(,"on":"face","name":{"feature":)" + in_quotes(path.substr(0, path.find('/'))) + R"(,"path":)" + in_quotes(path) + "}}";
    }
    std::string plate(const std::string &lifter) const { return face(lifter, {0, 1, 0}); } ///< What carries the weight.
    std::string back(const std::string &lifter) const { return face(lifter, {0, 0, -1}); } ///< What is screwed to the frame.
    std::string top(const std::string &instance) const { return side(instance, "line-3"); }   ///< Of what stands on the panel too: +y is up here.
    std::string under(const std::string &instance) const { return side(instance, "line-1"); }

    /** A mechanism under the panel, on an apron of its own, so far along it. */
    std::string under_panel(const std::string &file, double along) {
        const auto lifter = from_shelf(file, shifted(along + 100, 0, 20));
        join("fastened", plate(lifter), under(panel));
        join("fastened", side(place(model().instances.front()->source, shifted(along, 0, 0)), "end"), back(lifter));
        return lifter;
    }

    void weighs(const std::string &part, double kg) { act("set_weight", R"({"part":)" + in_quotes(part) + R"(,"kg":)" + json::write(json::Value{kg}) + "}"); }
    void dense(const std::string &part, double density) { act("set_weight", R"({"part":)" + in_quotes(part) + R"(,"density":)" + json::write(json::Value{density}) + "}"); }

    /** What a part is cut from, by the name of the material. */
    void cut_from(const std::string &part, const std::string &material, double thick = 18) {
        act("set_stock", R"({"part":)" + in_quotes(part) + R"(,"stock":{"id":"own","name":"Board","values":{"thickness":)" + std::to_string(thick) + R"(},"form":"sheet","material":)" + in_quotes(material) + "}}");
        const auto placed = assembly::placed_parts(model(), [] { return false; });
        for (const auto &body : placed->bodies)
            if (assembly::find(model(), body.path)->source == part)
                act("set_process", R"({"bodies":[)" + in_quotes(body.body) + R"(],"process":"cut"})");
    }

    /** A panel of some weight in pounds on a pair of mechanisms, the first of them on an apron that stays still. */
    void coffee_table(double pounds, const std::string &file = library_work::builtin(HEAVY).text) {
        act("set_units", R"({"units":"in_decimals"})");
        apron = place(box("Apron", 200, 40, 20));
        weighs(model().parts.back()->id, 5);
        panel_part = box("Lift panel", 600, 18, 400);
        weighs(panel_part, pounds * LB);
        one = from_shelf(file, shifted(100, 0, 20));
        join("fastened", side(apron, "end"), back(one));
        panel = place(panel_part, shifted(0, 60, 0));
        join("fastened", plate(one), under(panel));
        other = under_panel(file, 250);
    }
    /** A part of its own fastened to the top of the panel. */
    std::string on_top(const std::string &name, double kg = 0) {
        const auto part = box(name, 40, 10, 20);
        if (kg > 0)
            weighs(part, kg);
        const auto instance = place(part, shifted(20 + 60 * (stood_++), 78, 300));
        join("fastened", top(panel), under(instance));
        return instance;
    }

    /** The same project with a joint between two parts where they stand: only what it ties matters, not where. */
    Bench tied(assembly::solver::Type type, const std::string &still, const std::string &moving) const {
        auto changed = model();
        auto joint = *changed.mates.front();
        joint.id = "mate-" + std::to_string(900 + changed.mates.size());
        joint.type = type;
        joint.still = assembly::End{.place = still};
        joint.moving = assembly::End{.place = moving};
        changed.mates.push_back(std::make_shared<const assembly::Mate>(std::move(joint)));
        return Bench(std::move(changed));
    }

    json::Array checks(const std::string &args = "{}") const { return *apart("lift_checks", args).member("checks")->as<json::Array>(); }
    json::Value check(const std::string &args = "{}") const {
        const auto all = checks(args);
        if (all.size() != 1)
            throw std::runtime_error("not one set of mechanisms: " + json::write(json::Value{all}));
        return all.front();
    }
    std::string result() const { return text_of(check(), "result"); }
    std::string words() const { return text_of(check(), "words"); }
    std::string weight() const { return text_of(check(), "weight"); }
    /** The parts that were counted, or another list of the view, as `Panel, Handle`. */
    std::string listed(const char *list = "counted") const {
        const auto of = check();
        std::string all;
        for (const auto &one_of : *of.member(list)->as<json::Array>())
            all += (all.empty() ? "" : ", ") + (one_of.as<std::string>() ? *one_of.as<std::string>() : text_of(one_of, "name"));
        return all;
    }
    std::string swapped(const std::string &file, std::initializer_list<std::string> instances) {
        std::string ids;
        for (const auto &id : instances)
            ids += (ids.empty() ? "" : ",") + in_quotes(id);
        return refused("swap_mechanisms", R"({"instances":[)" + ids + R"(],"library":)" + library_file(file) + "}");
    }
  private:
    int stood_ = 0; ///< How many on_top() has placed.
};

} // namespace lift_work
