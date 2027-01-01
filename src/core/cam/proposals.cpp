#include "core/cam/proposals.h"

#include "core/attach/part_name.h"
#include "core/cam/hole_path.h"
#include "core/cam/hole_place.h"
#include "core/cam/isolate.h"
#include "core/cam/made.h"
#include "core/cam/milled_board.h"
#include "core/cam/order.h"
#include "core/cam/toolpath.h"
#include "core/cam/turn.h"
#include "core/cam/work_parts.h"
#include "core/features/hole_sizes.h"
#include "core/stock/library.h"
#include "core/tolerance/tolerance.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <map>
#include <numbers>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

/** Heights this close are the same, in mm. */
constexpr double LEVEL = 1e-3;
/** The radius of the small bit that a shape is tried with: where not even this one gets, nothing is proposed. */
constexpr double TRIED = 0.5;
/** A drill before a bore leaves at least this much of the diameter for it, in mm. */
constexpr double LEFT_TO_BORE = 0.5;

// trace: R-CAM-036.C5
/** What holds a board in its blank: four thin tabs, or as many as there is room for, since nobody typed them. */
json::Value board_tabs() { return json::Value{json::Object{{"count", json::Value{4.0}}, {"height", json::Value{0.5}}, {"width", json::Value{2.0}}, {"usual", json::Value{true}}}}; }

/** What two operations have in common that cut a face in the same way: their type, and for a contour its side. */
std::string way_of(const Operation &operation) {
    return operation.type == "contour" || operation.type == "outline" ? std::string(is_outline(operation) ? "contour outside" : "contour inside") : operation.type;
}

/** Reads the faces of the body one after the other and puts them with the operation that cuts them. */
class Reading {
  public:
    Reading(const Model &model, const Job &job, const Setup &setup, const Workpiece &piece) : piece_(piece), body_(job.body), steps_(steps_of(model)), reader_(piece), units_(model.units) {
        for (const auto &setup : job.setups)
            for (const auto &operation : setup.operations)
                for (const auto &one : operation.geometry)
                    if (const auto name = attach::part_name_from(one.member("face")))
                        cut_.emplace(way_of(operation), name->path);
        look_at_copper(model, job, setup);
    }

    void read(bool last, bool only, bool blank_is_larger) {
        for (std::uint32_t face = 1; face <= piece_.faces.size(); ++face)
            look_at(face);
        const auto rounds = rounds_of(piece_);
        for (const auto &round : rounds)
            if (!round.outer)
                opening(round);
        board_holes();
        for (const auto &round : rounds)
            if (round.outer && last && blank_is_larger && (!only || other_side_.empty()))
                add(nullptr, "Outline", "contour", round.walls, {.side = "outside", .need = {}, .tabs = is_board_});
    }

    Proposals result() {
        Proposals result{.operations = {}, .other_side = std::move(other_side_)};
        for (auto &one : found_) {
            if (one.operation.type != ISOLATE && !is_reached(one))
                continue;
            for (const auto face : one.faces)
                if (const auto name = piece_.body->name_of(kernel::Part::face, face, body_))
                    one.operation.geometry.push_back(json::Value{json::Object{{"face", attach::to_json(*name)}}});
            if (!one.operation.geometry.empty() || one.operation.type == ISOLATE)
                result.operations.insert(result.operations.begin() + static_cast<std::ptrdiff_t>(place_for(result.operations, one.operation)), std::move(one.operation));
        }
        return result;
    }

  private:
    struct More {
        std::string side = {};
        json::Object need = {};
        bool tabs = false; ///< Whether tabs hold what comes free.
    };
    struct Found {
        const Feature *step;
        Operation operation;
        std::vector<std::uint32_t> faces;
    };

    Made maker_of(std::uint32_t face) const {
        return maker(steps_, *piece_.body, face);
    }

    /** Whether an operation of the job cuts a face already, in the way of this one. */
    bool is_cut(const Operation &operation, std::uint32_t face) const {
        const auto way = way_of(operation);
        return std::ranges::any_of(piece_.body->index.faces().at(face - 1), [&](const std::string &path) { return cut_.contains({way, path}); });
    }

    void add(const Feature *step, const std::string &word, const std::string &type, const std::vector<std::uint32_t> &faces, More more) {
        Operation operation{.id = {}, .name = step ? word + " (" + step->name + ")" : word, .type = type, .geometry = {}, .tool = {}, .settings = {}, .need = std::move(more.need)};
        if (!more.side.empty())
            operation.settings.emplace("side", json::Value{std::move(more.side)});
        if (more.tabs)
            operation.settings.emplace("tabs", board_tabs());
        if (std::ranges::any_of(faces, [&](std::uint32_t face) { return is_cut(operation, face); }))
            return;
        // One operation for all that a step made of one kind (R-CAM-009 C1).
        auto same = std::ranges::find_if(found_, [&](const Found &one) { return one.step == step && one.operation.name == operation.name; });
        if (same == found_.end())
            same = found_.insert(found_.end(), {step, std::move(operation), {}});
        same->faces.insert(same->faces.end(), faces.begin(), faces.end());
    }

    void look_down(const Feature &step) {
        if (std::ranges::find(other_side_, step.name) == other_side_.end())
            other_side_.push_back(step.name);
    }

    // trace: R-CAM-009.C4
    void look_at(std::uint32_t face) {
        const auto [step, role] = maker_of(face);
        if (!step)
            return;
        const int facing = piece_.facing(face);
        const auto [low, high] = piece_.heights(face);
        const bool hole = step->type == "hole", slot = hole && setting(*step, "kind") == "slot";
        if (hole && !slot && role != "seat")
            return hole_face(*step, role, face);
        if (role == "floor" && step->type == "artwork") {
            if (facing == 1)
                add(step, "Engraving", "engrave", {face}, {});
            else if (facing == -1 && !is_cut(like("engrave"), face))
                look_down(*step);
            return;
        }
        if (step->type == "artwork" || !facing)
            return;
        if (facing == 1 && low < piece_.top - LEVEL)
            add(step, "Pocket", "pocket", {face}, {});
        else if (facing == -1 && high > piece_.bottom + LEVEL && !is_cut(like("pocket"), face))
            look_down(*step);
    }

    /** The round edges of a face of a hole: how wide it is at its foot and at its top, and whether it ends in a tip up there. */
    struct Rims {
        double low = 0, high = 0; ///< Diameters in mm; 0 where there is none.
        bool closed_above = false;
    };
    Rims rims_of(std::uint32_t face) const {
        const auto &anatomy = piece_.body->index.anatomy();
        const auto [low, high] = piece_.heights(face);
        Rims rims;
        for (const auto edge : anatomy.faces.at(face - 1)) {
            const auto &one = anatomy.edges.at(edge - 1);
            if (!one.from || one.from != one.to)
                continue;
            const auto look = kernel::looks(piece_.body->shape(), kernel::Part::edge, {edge});
            if (!look)
                continue;
            const double z = piece_.corners.at(one.from - 1), wide = look->front().size / std::numbers::pi;
            if (z < low + LEVEL)
                rims.low = std::max(rims.low, wide);
            if (z > high - LEVEL) {
                rims.high = std::max(rims.high, wide);
                const auto other = one.first == face ? one.second : one.first;
                rims.closed_above = rims.closed_above || (other && maker_of(other).role == "bottom");
            }
        }
        return rims;
    }

    void hole_face(const Feature &step, const std::string &role, std::uint32_t face) {
        const auto rims = rims_of(face);
        if (role == "bore") {
            if (is_made(face))
                return;
            if (rims.closed_above)
                return look_down(step);
            bore_face(step, face, rims.high);
        } else if (role == "head" && setting(step, "kind") == "countersink") {
            const auto [low, high] = piece_.heights(face);
            if (rims.low > rims.high) {
                if (!is_cut(like("countersink"), face))
                    look_down(step);
                return;
            }
            auto need = need_of_hole(rims.low);
            need.emplace("head", json::Value{rims.high});
            const double angle = 2 * std::atan2((rims.high - rims.low) / 2, high - low) * 180 / std::numbers::pi;
            need.emplace("angle", json::Value{std::round(angle * 1000) / 1000});
            add(&step, "Countersink", "countersink", {face}, {.side = {}, .need = std::move(need)});
        }
    }

    /** Whether the job makes a hole already. Its marks alone do not. */
    bool is_made(std::uint32_t face) const {
        return is_cut(like("drill"), face) || is_cut(like("peck_drill"), face) || is_cut(like("bore"), face);
    }

    // trace: R-CAM-013.C1, R-CAM-013.C2
    /** What makes a hole, one after the other: a mark for the drill, the hole itself, and then its thread or its exact width. */
    void bore_face(const Feature &step, std::uint32_t face, double wide) {
        auto need = need_of_hole(wide);
        const auto kind = setting(step, "kind");
        const bool tapped = kind == "tapped";
        if (!tapped && is_exact(step, wide)) {
            // The bore does the rest, so any drill that leaves it something will do. Without one the bore goes round from the start.
            if (wide / 2 < wide - LEFT_TO_BORE)
                add(&step, "Holes", "drill", {face}, {.side = {}, .need = {{"hole", json::Value{rounded_size(wide - LEFT_TO_BORE)}}, {"narrowest", json::Value{rounded_size(wide / 2)}}}});
            return add(&step, "Bore", "bore", {face}, {});
        }
        // A cone or a seat for the head comes around the hole, so nobody sees whether the drill wandered a little.
        if (kind != "countersink" && kind != "counterbore")
            add(&step, "Marks", "spot", {face}, {.side = {}, .need = need});
        add(&step, "Holes", "drill", {face}, {.side = {}, .need = std::move(need)});
        if (!tapped)
            return;
        if (const auto *size = features::hole_size(setting(step, "size")))
            add(&step, "Tap " + (size->inch ? features::thread_name(*size) : size->id), "tap", {face}, {.side = {}, .need = need_of_hole(size->nominal)});
    }

    /** Whether a hole has to be so exact that a drill, which cuts up to 0.05 mm beside its size, is not enough. */
    static bool is_exact(const Feature &step, double wide) {
        const auto tolerance = tolerance::of(step, "diameter", wide);
        return tolerance && (tolerance->type == tolerance::Type::fit || tolerance->upper - tolerance->lower < 0.1);
    }

    static double rounded_size(double value) { return std::round(value * 1e6) / 1e6; }
    static json::Object need_of_hole(double diameter) {
        return diameter > 0 ? json::Object{{"hole", json::Value{rounded_size(diameter)}}} : json::Object{};
    }

    /** An operation of a type, to ask whether the job has one like it. */
    static Operation like(const char *type) { return {.id = {}, .name = {}, .type = type, .geometry = {}, .tool = {}, .settings = {}}; }

    // trace: R-CAM-036.C1
    /** The copper that looks up in this setup, when nothing cuts around it yet, and whether the other side has some that waits. */
    void look_at_copper(const Model &model, const Job &job, const Setup &setup) {
        const auto source = board_copper(model, body_);
        if (!source)
            return;
        is_board_ = true;
        for (const auto &hole : source->board->form.holes)
            (hole.shape.core.size() == 1 ? round_ : slots_).push_back("/" + hole.name + (hole.shape.core.size() == 1 ? "/" : "-"));
        const auto side = copper_side(*source, piece_);
        const auto is_isolated = [&](bool here) {
            return std::ranges::any_of(job.setups, [&](const Setup &one) {
                const auto turn = turn_between(setup.flip, one.flip);
                return (turn == Turn::stays || turn == Turn::half) == here && std::ranges::any_of(one.operations, [](const Operation &operation) { return operation.type == ISOLATE; });
            });
        };
        if (!side.copper.empty() && !is_isolated(true))
            found_.push_back({nullptr, {.id = {}, .name = side.top ? "Isolation, top" : "Isolation, bottom", .type = ISOLATE, .geometry = {}, .tool = {}, .settings = {}}, {}});
        if (!side.below.empty() && !is_isolated(false))
            other_side_.emplace_back(side.top ? "Copper at the bottom" : "Copper at the top");
    }

    /** One drilling for each size of the holes of a board, the smallest first. */
    void board_holes() {
        for (const auto &[size, faces] : holes_) {
            const double wide = static_cast<double>(size) / 100;
            add(nullptr, "Holes " + stock::length_text(wide, units_), "drill", faces, {.side = {}, .need = {{"hole", json::Value{wide}}}});
        }
    }

    /** Whether a wall belongs to one of the holes of a board, by what their names begin with. */
    bool is_of(const std::vector<std::string> &holes, std::uint32_t face) const {
        return std::ranges::any_of(piece_.body->index.faces().at(face - 1), [&](const std::string &path) {
            return path.starts_with(body_) && std::ranges::any_of(holes, [&](const std::string &hole) { return path.compare(body_.size(), hole.size(), hole) == 0; });
        });
    }

    void opening(const Round &round) {
        for (const auto face : round.walls) {
            const auto [step, role] = maker_of(face);
            if (step && is_of(round_, face)) {
                if (!is_made(face))
                    holes_[std::lround(rims_of(face).high * 100)].push_back(face);
                return;
            }
            if (!step || step->type == "artwork" || (step->type == "hole" && setting(*step, "kind") != "slot"))
                continue;
            // A wall of it that the job cuts already speaks for the whole opening.
            if (is_board_ && std::ranges::any_of(round.walls, [&](std::uint32_t wall) { return is_cut({.id = {}, .name = {}, .type = "contour", .geometry = {}, .tool = {}, .settings = {{"side", json::Value{"inside"}}}}, wall); }))
                return;
            const bool slot = is_of(slots_, face);
            return add(step, slot ? "Slots" : "Opening", "contour", {face}, {.side = "inside", .need = {}, .tabs = is_board_ && !slot});
        }
    }

    // trace: R-CAM-009.C5
    /** Only what the bit gets to from above without cutting into something that stays. */
    bool is_reached(Found &one) {
        if (is_hole_work(one.operation.type)) {
            std::erase_if(one.faces, [&](std::uint32_t face) { return is_covered(face); });
            return !one.faces.empty();
        }
        if (one.operation.type == "engrave")
            return true;
        std::erase_if(one.faces, [&](std::uint32_t face) { return !room_of(one.operation, piece_, {.faces = {face}, .edges = {}}, TRIED).problem.empty(); });
        return !one.faces.empty();
    }

    /** Whether something that stays is above a hole. One that cannot be read stays in: its operation says what is wrong. */
    bool is_covered(std::uint32_t face) const {
        const auto found = reader_.round({face});
        return found.problem.empty() && !std::ranges::all_of(found.holes, [&](const RoundHole &hole) { return reader_.is_free(hole.at, hole.bottom, hole.top, hole.radius, hole.radius, 0); });
    }

    const Workpiece &piece_;
    std::string body_;
    Steps steps_;
    HoleReader reader_;
    std::set<std::pair<std::string, std::string>> cut_; ///< The way of an operation of the job, and the name of a face that it cuts.
    std::vector<Found> found_;
    std::vector<std::string> other_side_;
    std::map<long, std::vector<std::uint32_t>> holes_; ///< Of a board: their walls by the diameter, in hundredths of a mm.
    std::vector<std::string> round_, slots_; ///< What the names of the walls of the holes of a board begin with, after its own name.
    Units units_;
    bool is_board_ = false;
};

} // namespace

// trace: R-CAM-009.C1
Proposals proposals(const Model &model, const Job &job, const Setup &setup, const Workpiece &piece) {
    Reading reading(model, job, setup, piece);
    // A blank of the size of the part has nothing around it to cut away.
    const bool larger = job.blank.kind != "margin" || job.blank.margin > LEVEL;
    reading.read(&setup == &job.setups.back(), job.setups.size() == 1, larger);
    return reading.result();
}

} // namespace core::cam
