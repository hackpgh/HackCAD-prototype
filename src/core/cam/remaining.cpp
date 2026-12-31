#include "core/cam/remaining.h"

#include "core/cam/depth.h"
#include "core/cam/hole_place.h"
#include "core/cam/toolpath.h"
#include "core/cam/work_parts.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** Heights that differ by less are the same, in mm. */
constexpr double SAME = 1e-6;

bool is_contour(const Operation &operation) { return operation.type == "contour" || operation.type == "outline"; }

double width_of(const Job &job, const Operation &operation) {
    const auto *tool = tool_in(job, operation.tool);
    return tool && tool->bit ? tool->bit->width() : 0;
}

/** The faces that an operation is for; a facing without any takes the top. Nothing when one of them is not found. */
std::optional<Chosen> chosen_by(const Workpiece &piece, const Operation &operation) {
    if (!operation.on || !has_toolpath(operation.type) || (operation.geometry.empty() && operation.type != "face"))
        return {};
    auto target = target_of(*piece.body, operation.geometry);
    if (!target.problem.empty())
        return {};
    if (operation.type == "face" && target.chosen.faces.empty())
        target.chosen.faces = top_faces(piece);
    return std::move(target.chosen);
}

/** The floors of an operation that is no hole. */
std::vector<Floor> floors_of(const Job &job, const Workpiece &piece, const Operation &operation, const Chosen &chosen) {
    const double radius = width_of(job, operation) / 2;
    return (operation.type == "face" ? face_room(piece, chosen.faces, radius, number_in(operation.settings, "depth")) : room_of(operation, piece, chosen, radius)).floors;
}

/** How high the whole blank still is after an operation; nothing when some of it stays as high as it was. */
std::optional<double> lowered_to(const Job &job, const Workpiece &piece, const Operation &operation) {
    // Where the part itself is as high as the blank, no cut takes all of the top off.
    if (part_below(piece) < SAME || (operation.type != "face" && operation.type != "pocket"))
        return {};
    const auto chosen = chosen_by(piece, operation);
    if (!chosen)
        return {};
    const double radius = width_of(job, operation) / 2;
    const auto &block = piece.block;
    std::optional<double> result;
    for (const auto &floor : floors_of(job, piece, operation, *chosen)) {
        const bool no_wall = std::ranges::all_of(floor.room.rings(), [](const Ring &ring) { return std::ranges::all_of(ring, [](const cutting::Piece &one) { return one.source == OPEN; }); });
        const auto reached = [&](Point corner) { return floor.room.holds(corner) && floor.room.nearest(corner).distance >= radius - 1e-3; };
        if (no_wall && floor.z < piece.blank_top - SAME && reached(block.low) && reached(block.high) && reached({block.low.x, block.high.y}) && reached({block.high.x, block.low.y}))
            result = std::min(result.value_or(floor.z), floor.z);
    }
    return result;
}

/** The body of a job, and the setups of it one after the other. */
class Walk {
  public:
    Walk(const Model &model, const Job &job, const Box &whole) : model_(model), job_(job), whole_(whole), left_{.blank = whole, .zero = job.zero} {}

    const Remaining &left() const { return left_; }

    std::optional<Workpiece> piece(const Setup &setup) {
        if (!body_)
            body_ = attach::bodies_of(model_)(job_.body);
        return body_ ? workpiece(body_, left_.blank, left_.frame(setup)) : std::nullopt;
    }

    /** Whether all of the top may come off in a setup. */
    bool may_lower(const Setup &setup, const Box &part) const {
        const bool over = setup.flip != "none";
        return (over ? part.low.z - left_.blank.low.z : left_.blank.high.z - part.high.z) > SAME &&
               std::ranges::any_of(setup.operations, [](const Operation &one) { return one.on && (one.type == "face" || one.type == "pocket"); });
    }

    void cut(const Setup &setup, const Workpiece &piece) {
        double top = piece.blank_top;
        for (const auto &operation : setup.operations) {
            const auto to = lowered_to(job_, piece, operation);
            if (!to || *to > top - SAME)
                continue;
            left_.taken.push_back({.operation = operation.name, .setup = setup.name, .off = top - *to});
            top = *to;
        }
        if (top > piece.blank_top - SAME)
            return;
        (setup.flip == "none" ? left_.blank.high.z : left_.blank.low.z) = piece.frame.in_model({0, 0, top}).z;
        if (left_.zero.at)
            left_.zero.at->z = std::clamp(whole_.low.z + job_.zero.at->z, left_.blank.low.z, left_.blank.high.z) - left_.blank.low.z;
    }

  private:
    const Model &model_;
    const Job &job_;
    const Box &whole_;
    std::shared_ptr<const attach::Body> body_;
    Remaining left_;
};

/** How far down an operation cuts at a point; nothing when it does not cut there. */
std::optional<double> cut_at(const Job &job, const Workpiece &piece, const Operation &operation, Point at) {
    const auto chosen = chosen_by(piece, operation);
    if (!chosen)
        return {};
    std::optional<double> result;
    const auto take = [&](double z) { result = std::min(result.value_or(z), z); };
    if (is_hole_work(operation.type)) {
        const HoleReader reader(piece);
        for (const auto &hole : reader.round(chosen->faces).holes)
            if (apart(hole.at, at) < hole.radius)
                take(hole.through && operation.type != "spot" ? piece.blank_bottom : hole.bottom);
        for (const auto &cone : reader.cones(chosen->faces).holes)
            if (apart(cone.at, at) < cone.radius)
                take(cone.surface);
        return result;
    }
    const double width = width_of(job, operation);
    for (const auto &floor : floors_of(job, piece, operation, *chosen)) {
        if (!floor.room.holds(at))
            continue;
        // A contour cuts only as wide as its bit, beside its walls.
        const bool beside = std::ranges::any_of(floor.along, [&](const auto &wanted) { return Space({floor.room.rings()[wanted.first]}).nearest(at).distance < width; });
        if (!is_contour(operation) || beside)
            take(floor.z);
    }
    return result;
}

/** The cut of a setup before that took away what the zero is measured on; empty when that is still there. */
std::string zero_gone(const Job &job, const Remaining &now, const Setup &setup, const std::vector<std::pair<const Setup *, Workpiece>> &before) {
    const auto frame = now.frame(setup);
    const bool over = setup.flip != "none";
    const double top = over ? now.blank.low.z : now.blank.high.z;
    if (std::abs(frame.origin.z - top) > SAME) // at the underside, or on a side
        return {};
    for (const auto &[one, piece] : before)
        for (const auto &operation : one->operations) {
            const auto at = piece.frame.in_machine(frame.origin);
            const auto down = cut_at(job, piece, operation, {at.x, at.y});
            const bool same_side = (one->flip != "none") == over;
            if (down && (same_side ? *down < piece.frame.in_machine({0, 0, top}).z - SAME : *down <= piece.blank_bottom + SAME))
                return "The zero is on the top of the blank, and " + operation.name + " in setup " + one->name + " cuts the blank away there. Choose another place for the zero, or put it at the underside.";
        }
    return {};
}

/** What becomes of the tabs of the setups before when the side that they are on comes off. */
void look_at_tabs(const Model &model, const Job &job, const Remaining &after, const Setup &setup, const std::vector<std::pair<const Setup *, Workpiece>> &before, std::vector<std::string> &notes) {
    const bool over = setup.flip != "none";
    for (const auto &[one, piece] : before) {
        if ((one->flip != "none") == over)
            continue;
        const double off = piece.frame.in_machine({0, 0, over ? after.blank.low.z : after.blank.high.z}).z - piece.blank_bottom;
        for (const auto &operation : one->operations) {
            const auto chosen = is_contour(operation) && off > SAME ? chosen_by(piece, operation) : std::nullopt;
            const auto wish = tabs_in(operation.settings, piece.blank_top - piece.blank_bottom);
            if (!chosen || wish.count == 0 || std::ranges::none_of(floors_of(job, piece, operation, *chosen), &Floor::through))
                continue;
            const auto name = operation.name + " in setup " + one->name;
            notes.push_back(wish.height - off < SAME ? after.taken.back().operation + " takes off the tabs of " + name + ", and what they hold comes loose. Cut the outline in the last setup."
                                                     : after.taken.back().operation + " leaves only " + stock::length_text(wish.height - off, model.units) + " of the height of the tabs of " + name + ".");
        }
    }
}

} // namespace

Remaining remaining(const Model &model, const Job &job, const Box &whole, const Setup &setup) {
    Walk walk(model, job, whole);
    const auto part = cut_of(model, job.body);
    for (const auto &one : job.setups) {
        if (one.id == setup.id)
            break;
        if (part.problem.empty() && walk.may_lower(one, part.box))
            if (const auto piece = walk.piece(one))
                walk.cut(one, *piece);
    }
    return walk.left();
}

// trace: R-CAM-040.C7
std::string cut_first(const Remaining &left, Units units) {
    if (left.taken.empty())
        return {};
    std::string all;
    for (std::size_t i = 0; i < left.taken.size(); ++i) {
        const auto &one = left.taken[i];
        all += (i == 0 ? "" : i + 1 < left.taken.size() ? ", " : " and ") + one.operation + " in setup " + one.setup + " takes " + stock::length_text(one.off, units);
    }
    return "Cut first what comes before: " + all + " off the blank. This setup counts on the " + stock::length_text(left.blank.size().z, units) + " that are left.";
}

// trace: R-CAM-040.C7, R-CAM-040.C8
std::vector<std::string> notes_of(const Model &model, const Job &job, const Box &whole, const Setup &setup) {
    const auto own = std::ranges::find(job.setups, setup.id, &Setup::id);
    if (own == job.setups.begin() || own == job.setups.end())
        return {};
    std::vector<std::string> notes;
    Walk walk(model, job, whole);
    std::vector<std::pair<const Setup *, Workpiece>> before;
    for (auto one = job.setups.begin(); one != own; ++one)
        if (auto piece = walk.piece(*one)) {
            walk.cut(*one, *piece);
            before.emplace_back(&*one, *std::move(piece));
        }
    if (auto first = cut_first(walk.left(), model.units); !first.empty())
        notes.push_back(std::move(first));
    if (auto gone = zero_gone(job, walk.left(), setup, before); !gone.empty())
        notes.push_back(std::move(gone));
    const auto known = walk.left().taken.size();
    if (const auto piece = walk.piece(setup))
        walk.cut(setup, *piece);
    if (walk.left().taken.size() > known)
        look_at_tabs(model, job, walk.left(), setup, before, notes);
    return notes;
}

// trace: R-CAM-040.C6
std::optional<Workpiece> workpiece_in(const Model &model, const Job &job, const Setup &setup) {
    const auto placed = place(model, job.body, job.blank);
    auto body = placed.problem.empty() ? attach::bodies_of(model)(job.body) : nullptr;
    if (!body)
        return {};
    const auto left = remaining(model, job, *placed.blank, setup);
    return workpiece(std::move(body), left.blank, left.frame(setup));
}

} // namespace core::cam
