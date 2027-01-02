// A board whose copper does not lie flat, and somebody who measures it, for the tests of the height map (R-CAM-037).
#pragma once

#include "board_milling_work.h"
#include "core/cam/height_commands.h"
#include "core/cam/height_map.h"
#include "core/cam/height_spot.h"
#include "core/cam/isolate.h"

#include <cmath>
#include <cstddef>
#include <functional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace height_work {

using namespace board_milling_work;
using board_files::files;
using board_files::pad;
using board_files::trace;

/** How high the copper is at a place of a setup, in mm over the zero. */
using Ground = std::function<double(double x, double y)>;

/** The block that a machine with a probe has in the tests. */
inline const std::string PROBE_BLOCK = "G38.2 Z{probe_depth} F{probe_feed}";

inline cam::Machine probing() {
    auto machine = known_machine();
    machine.probe = true;
    machine.dialect.blocks["probe"] = PROBE_BLOCK;
    return machine;
}

/** Copper whose isolation is about 80 x 60 mm large, in the middle of a board of 100 x 80 mm, with a hole. */
inline Layers wide_board() {
    return {.width = 100, .height = 80, .top = Copper{trace({{11, 11}, {89, 11}, {89, 69}}, 1.5), trace({{11, 20}, {11, 69}, {80, 69}, {30, 30}}, 1.5), pad({60, 25}, 4)}, .holes = {{.at = {60, 25}, .size = 1}}};
}

struct MapMill : BoardMill {
    cam::Machine machine = known_machine();
    using BoardMill::BoardMill;

    std::string setup(std::size_t place = 0) const { return job().setups.at(place).id; }
    const cam::HeightMap &map(std::size_t place = 0) const { return job().setups.at(place).height_map; }

    json::Value heights(std::size_t place = 0) const { return heights_in(job().setups.at(place).id, {machine}); }
    json::Value heights_in(const std::string &setup, const std::vector<cam::Machine> &machines) const {
        json::Array all;
        for (const auto &one : machines)
            all.push_back(cam::to_json(one));
        const json::Value args{json::Object{{"setup", text(setup)}, {"machines", {std::move(all)}}}};
        EXPECT_EQ(schema::check(args, *schema::definition("query:height_map")).value_or(""), "");
        auto result = cam::height_views().front().read(*this, args);
        EXPECT_EQ(schema::check(result, *schema::definition("view:height_map")).value_or(""), "") << json::write(result);
        return result;
    }
    static std::string said(const json::Value &view, const char *name) {
        const auto *value = view.member(name);
        return value ? *value->as<std::string>() : "";
    }

    /** What the window sends with every height: what was seen when it was measured. */
    json::Object seen(const json::Value &view, std::size_t place) const {
        return {{"setup", text(job().setups.at(place).id)}, {"area", *view.member("area")}, {"place", *view.member("place")}, {"columns", *view.member("columns")}, {"rows", *view.member("rows")}, {"machines", {json::Array{cam::to_json(machine)}}}};
    }
    std::string turn(bool on, std::size_t place = 0) { return refused("change_height_map", {{"setup", text(setup(place))}, {"on", json::Value{on}}}); }

    /** The lines of a file with the places and heights as this machine counts them, where the copper has these heights. */
    std::string measured(const Ground &ground, std::size_t place = 0, bool inches = false) const {
        const auto view = heights(place);
        std::ostringstream lines;
        lines.precision(9);
        for (const auto &one : cam_work::list(view, "points")) {
            const double x = *one.member("x")->as<double>(), y = *one.member("y")->as<double>(), unit = inches ? 25.4 : 1;
            const auto axis = [&](std::size_t i, double value) { return value * machine.axes[i].direction * machine.axes[i].scale / unit; };
            lines << axis(0, x) << " " << axis(1, y) << " " << axis(2, ground(x, y)) << "\n";
        }
        return lines.str();
    }
    /** Loads a file; empty when it was taken. */
    std::string load(std::string lines, std::size_t place = 0, bool inches = false) {
        auto args = seen(heights(place), place);
        args.insert_or_assign("text", text(std::move(lines)));
        args.insert_or_assign("inches", json::Value{inches});
        return refused("load_heights", std::move(args));
    }
    /** Types what stands at the machine for a point, from 1. */
    std::string type(int point, double reading, std::size_t place = 0, bool inches = false) {
        auto args = seen(heights(place), place);
        args.insert_or_assign("points", json::Value{json::Array{json::Value{json::Object{{"point", num(point)}, {"z", num(reading)}}}}});
        args.insert_or_assign("inches", json::Value{inches});
        return refused("set_heights", std::move(args));
    }

    /** What is asked about the heights now; empty when nothing is. */
    std::string question(std::size_t place = 0) const {
        const auto view = heights(place);
        const auto *doubt = view.member("doubt");
        return doubt ? said(*doubt, "question") : "";
    }
    /** Says that what a question asks about is right. */
    std::string confirm(const std::string &question) {
        auto args = seen(heights(), 0);
        args.insert_or_assign("points", json::Value{json::Array{}});
        args.insert_or_assign("confirm", text(question));
        return refused("set_heights", std::move(args));
    }
    std::string confirm() { return confirm(question()); }

    cam::Program planned() {
        auto found = cam::program_of(*document().snapshot(), job(), &machine, store);
        EXPECT_EQ(found.problem, "");
        return found.program ? *std::move(found.program) : cam::Program{};
    }
    /** Says that the blank is held with tape, which is in nobody's way. */
    void tape() { params_fixtures::run(*this, cam_work::command("change_job", {{"job", text(job().id)}, {"setup", text(setup())}, {"workholding", {json::Object{{"kind", text("tape")}}}}})); }
    /** What the job as it is now would be posted as, after a simulation of it. */
    cam::Posting posted(bool dry_run = false, const std::function<void(std::string &)> &damage = {}, const cam::Proof *old = nullptr) {
        auto work = job();
        const auto model = document().snapshot();
        const auto left = cam::blanks_of(*model, work, cam::place(*model, work.body, work.blank), &cam::never_stop);
        for (std::size_t i = 0; i < left.size(); ++i)
            work.setups[i].holding.confirmed = cam::grip_of(*model, work, i, left[i]).key;
        last = old ? *old : prove(*model, work, machine);
        return cam::post(*model, work, {machine}, &last, {.written = {.project = "Board", .date = "2027-01-01", .version = "0.1"}, .dry_run = dry_run}, &cam::never_stop, damage);
    }
    cam::Proof last; ///< Of the simulation behind `posted()`.
};

inline const cam::Planned &isolation_of(const cam::Program &program, std::size_t setup = 0) {
    for (const auto &one : program.setups.at(setup).operations)
        if (one.type == cam::ISOLATE)
            return one;
    throw std::runtime_error("no isolation");
}

/** Copper that falls by 0.4 mm from the left of an area to its right. */
inline Ground falling(const json::Value &view) {
    const auto &area = list(view, "area");
    const double left = *area[0].as<double>(), right = *area[2].as<double>();
    return [left, right](double x, double) { return 0.2 - 0.4 * (x - left) / (right - left); };
}

} // namespace height_work
