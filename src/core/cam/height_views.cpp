/**
 * The view `height_map`: the grid of a setup with its heights, where the isolations go in it, and how its points are measured. The ways
 * are always those of the flat cut, so the grid does not move with what was measured in it. It is read beside the window.
 */
#include "core/cam/cam.h"
#include "core/cam/cut_before.h"
#include "core/cam/gcode_header.h"
#include "core/cam/height_commands.h"
#include "core/cam/height_map.h"
#include "core/cam/height_spot.h"
#include "core/cam/isolate.h"
#include "core/cam/machine.h"
#include "core/cam/placement.h"
#include "core/cam/probe_file.h"
#include "core/cam/program.h"
#include "core/cam/run_time.h"
#include "core/cam/touch_off.h"
#include "core/cam/turn.h"
#include "core/document.h"
#include "core/json_fields.h"
#include "core/session.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

json::Value text(std::string value) { return {std::move(value)}; }

/** So many numbers of ways are given at the most; a picture with more of them shows nothing that one without does not. */
constexpr std::size_t MOST_DRAWN = 400'000;

/**
 * The job with the isolations of one setup, cut flat: what has to be measured depends on these alone. With `before` also what is cut
 * before the first of them, for it may take the copper away under a point.
 */
Job to_measure(const Job &job, const std::string &setup, bool before) {
    Job result = job;
    bool comes = before;
    for (auto &one : result.setups) {
        one.height_map.on = false;
        for (auto &operation : one.operations) {
            const bool is_it = one.id == setup && operation.type == ISOLATE;
            if (is_it && operation.on)
                comes = false;
            operation.on = operation.on && (is_it || comes);
        }
        if (one.id == setup)
            comes = false;
    }
    return result;
}

/** The ways of a path that cut, each as x, y, x, y and so on. */
void add_ways(json::Array &ways, std::size_t &count, const Path &path) {
    cutting::Point at;
    json::Array way;
    const auto close = [&] {
        if (way.size() > 2)
            ways.push_back(json::Value{std::move(way)});
        way = {};
    };
    const auto put = [&](cutting::Point p) {
        way.push_back(json::Value{p.x});
        way.push_back(json::Value{p.y});
        count += 2;
    };
    for (const auto &move : path.moves) {
        if (move.motion == Motion::rapid) {
            close();
        } else if (cutting::apart(at, move.to) > 1e-9 && count < MOST_DRAWN) {
            if (way.empty())
                put(at);
            if (move.sweep != 0)
                for (const double part : {0.25, 0.5, 0.75})
                    put(point_on(at, move, part));
            put(move.to);
        }
        at = move.to;
    }
    close();
}

/** Why a point cannot be measured with a machine that goes there by itself; empty when it can. */
std::string hindrance(const PlannedSetup &setup, const cutting::Box &block, const CutBefore &cut, cutting::Point p) {
    if (p.x < block.low.x || p.x > block.high.x || p.y < block.low.y || p.y > block.high.y)
        return "lies beside the blank";
    const double radius = bit_radius(setup);
    for (const auto &one : setup.obstacles) {
        const double x = std::max({one.box.low.x - p.x, 0.0, p.x - one.box.high.x}), y = std::max({one.box.low.y - p.y, 0.0, p.y - one.box.high.y});
        if (std::hypot(x, y) < radius + one.keep)
            return "is too near to " + one.name;
    }
    // trace: R-CAM-037.C23
    if (const auto what = cut.cut_at(p, radius + BESIDE_A_CUT); !what.empty())
        return "is on or next to a place that " + what + " cuts away before";
    return {};
}

/** Nobody can see a wrong sign on all heights, so what it has to be is said. */
std::string sign_text(const Machine *machine) {
    const bool is_down = machine && reading_of(1, *machine) < 0;
    return std::string("Copper that lies lower than the zero is a ") + (is_down ? "plus" : "minus") + " number.";
}

std::string side_text(const Setup &setup) {
    if (setup.flip == "none")
        return "the side that is up when the job begins";
    return "the blank turned over around " + std::string(setup.flip == "x" ? "X" : "Y");
}

/** What is said on top of a probing file. */
std::vector<std::string> heading(const Model &model, const Job &job, const Setup &setup, const Machine &machine, std::size_t points) {
    std::vector<std::string> result{"HackCAD height map, setup " + setup.name + " of " + job.name + ", " + std::to_string(points) + " points",
                                    "Machine " + machine.name,
                                    "For " + side_text(setup) + " only",
                                    "Measures only. Leave the spindle off and the bit in that will cut",
                                    "Set X, Y and Z zero for this setup first. Do not change X and Y before the cut",
                                    same_spot_text(job, setup.name, measures_bits(machine), model.units),
                                    spot_gone_text(),
                                    "Connect the probe to the bit and the copper, and touch them by hand to test it",
                                    "It goes down to " + stock::length_text(PROBE_DEPTH, model.units) + " below the zero. If nothing is touched, the program stops with an error: do not resume it. The bit may stand in the board then: raise it by hand before anything else moves"};
    if (auto doubt = untested(machine))
        result.push_back(*std::move(doubt));
    return result;
}

class View {
  public:
    View(const Model &model, const Job &job, const Setup &setup, const Machine *machine, const Stop &stop) : model_(model), job_(job), setup_(setup), map_(setup.height_map), machine_(machine), stop_(stop) {}

    json::Value read() {
        put("setup", text(setup_.id));
        put("name", text(setup_.name));
        put("on", json::Value{map_.on});
        put("columns", json::Value{static_cast<double>(map_.columns)});
        put("rows", json::Value{static_cast<double>(map_.rows)});
        put("count", json::Value{static_cast<double>(map_.count())});
        put("size", json::Value{static_cast<double>(map_.size())});
        if (!map_.dropped.empty())
            put("dropped", text(map_.dropped));
        put("zero", text(same_spot_text(job_, setup_.name, machine_ && measures_bits(*machine_), model_.units) + " " + spot_gone_text() + " " + sign_text(machine_)));
        put("side", text(lying()));
        put("units", text(machine_ && machine_->units == "in" ? "in" : "mm"));
        if (machine_)
            put("machine", text(machine_->name));
        const auto refusal = look();
        if (stopped_)
            return {json::Object{{"stopped", {true}}}};
        if (!refusal.empty())
            put("problem", text(refusal));
        const auto by_hand = machine_ ? no_probe(*machine_) : std::string("Choose a machine for the job first. The heights count for that machine only.");
        put("method", text(by_hand.empty() ? "probe" : "hand"));
        if (!by_hand.empty())
            put("byHand", text(by_hand));
        if (by_hand.empty() && refusal.empty())
            probe();
        return {std::move(result_)};
    }

  private:
    void put(const char *name, json::Value value) { result_.insert_or_assign(name, std::move(value)); }

    /** Finds the area, the blank and what stands around it; gives the reason when there is nothing to measure. */
    std::string look() {
        auto job = to_measure(job_, setup_.id, true);
        const auto place = static_cast<std::size_t>(std::ranges::find(job.setups, setup_.id, &Setup::id) - job.setups.begin());
        const auto piece = workpiece_in(model_, job, job.setups[place], stop_);
        if (stop_()) {
            stopped_ = true;
            return {};
        }
        if (!piece)
            return "The body of this job cannot be built or placed in its blank. Repair it first.";
        block_ = piece->block;
        put("blank", box(block_));
        put("place", text(place_key(*piece)));
        if (std::ranges::none_of(job.setups[place].operations, [](const Operation &one) { return one.on && one.type == ISOLATE; }))
            return "Setup " + setup_.name + " has no isolation cut, and only these follow a height map.";
        auto planning = program_of(model_, job, machine_, paths(), stop_);
        if (planning.stopped) {
            stopped_ = true;
            return {};
        }
        if (!planning.program) { // perhaps only what comes before cannot be worked out
            unknown_ = planning.problem;
            job = to_measure(job_, setup_.id, false);
            planning = program_of(model_, job, machine_, paths(), stop_);
            if (planning.stopped) {
                stopped_ = true;
                return {};
            }
        }
        if (!planning.program)
            return planning.problem;
        program_ = std::move(planning.program);
        index_ = place;
        cut_.emplace(*program_, job, place);
        cutting::Box cut;
        json::Array ways;
        std::size_t drawn = 0;
        for (const auto &one : program_->setups[place].operations)
            for (const auto &path : one.type == ISOLATE ? one.path.paths : decltype(one.path.paths){}) {
                cut.add(cut_box(*path));
                add_ways(ways, drawn, *path);
            }
        if (cut.empty())
            return "The isolation cuts of setup " + setup_.name + " have no way to follow.";
        put("ways", json::Value{std::move(ways)});
        const auto needed = grid_area(cut);
        area_ = map_.heights.empty() ? needed : map_.area;
        put("area", box(area_));
        points();
        if (auto fault = zero_fault(*piece, model_.units); !fault.empty())
            return fault;
        if (auto fault = zero_gone(); !fault.empty())
            return fault;
        doubts();
        if (auto gone = cut_away_fault(*cut_, program_->setups[place], map_); !gone.empty())
            put("cutAway", text(std::move(gone)));
        if (map_.heights.empty())
            return {};
        if (cut.low.x < area_.low.x - 1e-6 || cut.low.y < area_.low.y - 1e-6 || cut.high.x > area_.high.x + 1e-6 || cut.high.y > area_.high.y + 1e-6)
            return "The isolation cuts go beyond the grid that was measured. Clear the heights and measure all points again.";
        if (machine_ && json_fields::text_of(json::Value{map_.measured_for}, "reading") != reading_key(*machine_))
            return "The units, directions or scales of " + machine_->name + " were changed after the heights were measured. Clear them and measure all points again.";
        if (json_fields::text_of(json::Value{map_.measured_for}, "place") != place_key(*piece))
            return "The blank lies or measures differently than when the heights were measured. Clear them and measure all points again.";
        if (map_.complete()) {
            auto setup = setup_;
            setup.height_map.on = true;
            for (const auto &one : open_questions(map_)) // said beside the problem: they can be answered here
                confirm(setup.height_map, one);
            return levelling_of(job_, setup, *piece, model_.units).problem;
        }
        return {};
    }

    // trace: R-CAM-037.C27
    /** How the blank lies in this setup, so that nobody measures the other side. */
    std::string lying() const {
        const auto place = static_cast<std::size_t>(std::ranges::find(job_.setups, setup_.id, &Setup::id) - job_.setups.begin());
        const auto turn = turn_sentence(job_, place);
        return "Setup " + setup_.name + ": " + side_text(setup_) + "." + (turn.empty() ? "" : " " + turn);
    }

    // trace: R-CAM-037.C21
    /** Why Z cannot be set at the zero of the job when its heights are measured. */
    std::string zero_gone() const {
        const double radius = bit_radius(program_->setups[index_]);
        if (auto fault = spot_fault(*program_, index_, radius); !fault.empty())
            return fault;
        if (const auto what = cut_->cut_at({0, 0}, TOUCHED); !what.empty())
            return "Z cannot be set at the zero, because " + what + " cuts the blank away there before. Choose another zero on the top, where nothing is cut, and measure again.";
        return {};
    }

    // trace: R-CAM-037.C22
    void doubts() {
        const auto open = open_questions(map_);
        if (open.empty())
            return;
        json::Object first{{"question", text(question_text(map_, open.front(), model_.units))}, {"text", text(questions_text(map_, open, model_.units))}};
        if (open.front().about == Question::About::unit)
            first.emplace("unit", text(machine_ && machine_->units == "in" ? "mm" : "in"));
        else if (is_about_point(open.front()))
            first.emplace("point", json::Value{static_cast<double>(open.front().point + 1)});
        put("doubt", {std::move(first)});
    }

    static json::Value box(const cutting::Box &one) { return {json::Array{json::Value{one.low.x}, json::Value{one.low.y}, json::Value{one.high.x}, json::Value{one.high.y}}}; }

    void points() {
        points_ = grid_points(area_, map_.columns, map_.rows);
        json::Array all;
        std::optional<std::size_t> low, high;
        const auto open = open_questions(map_);
        for (std::size_t i = 0; i < points_.size(); ++i) {
            json::Object one{{"point", json::Value{static_cast<double>(i + 1)}}, {"x", json::Value{points_[i].x}}, {"y", json::Value{points_[i].y}}};
            if (machine_) { // whoever goes there by hand reads the axes of the machine
                const auto shown = [&](double length, std::size_t axis) { return json::Value{length * machine_->axes.at(axis).direction * machine_->axes.at(axis).scale}; };
                one.insert_or_assign("shown_x", shown(points_[i].x, 0));
                one.insert_or_assign("shown_y", shown(points_[i].y, 1));
            }
            if (std::ranges::any_of(open, [&](const Question &asked) { return is_about_point(asked) && asked.point == i; }))
                one.insert_or_assign("doubtful", json::Value{true});
            if (auto why = hindrance(program_->setups[index_], block_, *cut_, points_[i]); !why.empty())
                one.insert_or_assign("hindered", text(std::move(why)));
            if (i < map_.heights.size() && map_.heights[i]) {
                const double height = *map_.heights[i];
                one.insert_or_assign("height", json::Value{height});
                if (machine_)
                    one.insert_or_assign("reading", json::Value{reading_of(height, *machine_)});
                if (!low || height < *map_.heights[*low])
                    low = i;
                if (!high || height > *map_.heights[*high])
                    high = i;
            }
            all.push_back(json::Value{std::move(one)});
        }
        put("points", json::Value{std::move(all)});
        if (low)
            put("lowest", json::Value{static_cast<double>(*low + 1)});
        if (high)
            put("highest", json::Value{static_cast<double>(*high + 1)});
    }

    // trace: R-CAM-037.C2, R-CAM-037.C4
    void probe() {
        const auto refuse = [&](const std::string &why) { put("noFile", text(why)); };
        for (std::size_t i = 0; i < points_.size(); ++i)
            if (const auto why = hindrance(program_->setups[index_], block_, *cut_, points_[i]); !why.empty())
                return refuse("Point " + std::to_string(i + 1) + " " + why + ", so no probing file can be made. Choose another number of columns or rows, or move what is in the way.");
        if (!unknown_.empty())
            return refuse("HackCAD cannot tell what is cut away before the isolation: " + unknown_ + " Repair that first, or measure by hand and keep away from holes.");
        const auto &setup = program_->setups[index_];
        if (!setup.unheld.empty())
            return refuse("HackCAD cannot tell whether the probe keeps clear of what holds the blank. Say in the setup of the job how it is held.");
        if (const auto fit = fit_of(program_->blank, reach_of(machine_), machine_->name, model_.units); fit.state == Fit::State::large)
            return refuse(fit.text);
        auto made = probe_file({.machine = *machine_, .points = points_, .safe = safe_height(*program_, index_), .stem = job_.name + " " + setup_.name, .heading = heading(model_, job_, setup_, *machine_, points_.size())});
        if (const auto *fault = std::get_if<std::string>(&made))
            return refuse(*fault);
        auto &file = std::get<NamedText>(made);
        put("file", json::Value{json::Object{{"name", text(std::move(file.name))}, {"text", text(std::move(file.text))}}});
    }

    const Model &model_;
    const Job &job_;
    const Setup &setup_;
    const HeightMap &map_;
    const Machine *machine_;
    const Stop &stop_;
    json::Object result_;
    std::optional<Program> program_;
    std::optional<CutBefore> cut_;
    std::string unknown_; ///< Why what is cut before the isolation is not known.
    std::size_t index_ = 0;
    cutting::Box area_, block_;
    std::vector<cutting::Point> points_;
    bool stopped_ = false;
};

// trace: R-CAM-037.C1, R-CAM-037.C2, R-CAM-037.C3
json::Value height_map(const Model &model, const json::Value &args, const Stop &stop) {
    const auto wanted = json_fields::text_of(args, "setup");
    const auto machines = machines_in(args);
    for (const auto &job : model.jobs)
        for (const auto &setup : job->setups)
            if (setup.id == wanted)
                return View(model, *job, setup, find(machines, job->machine.id), stop).read();
    return {json::Object{}};
}

json::Value beside(const Session &session, const json::Value &args) {
    return height_map(*session.document().snapshot(), args, [] { return false; });
}

} // namespace

std::vector<NamedView> height_views() { return {{"height_map", &beside, true}}; }
std::vector<ApartView> height_apart_views() { return {{"height_map", &height_map}}; }

} // namespace core::cam
