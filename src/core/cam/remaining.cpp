#include "core/cam/remaining.h"

#include "core/cam/blank_left.h"
#include "core/cam/depth.h"
#include "core/cam/hole_place.h"
#include "core/cam/made.h"
#include "core/cam/material.h"
#include "core/cam/toolpath.h"
#include "core/cam/work_parts.h"
#include "core/eval/plan.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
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

/** A name for an operation that says where it is. */
std::string name_in(const Operation &operation, const Setup &setup) { return operation.name + " in setup " + setup.name; }

Face bit_side(const Setup &setup) { return setup.flip == "none" ? Face::top : Face::underside; }
double &side_of(Box &box, Face side) { return side == Face::top ? box.high.z : box.low.z; }
double side_of(const Box &box, Face side) { return side == Face::top ? box.high.z : box.low.z; }
/** How much farther out a height is than another. */
double farther(Face side, double z, double than) { return side == Face::top ? z - than : than - z; }

/** The setups of a job one after the other, and what each of them cuts out of the blank. */
class Walk {
  public:
    /** A setup that was cut. */
    struct Done {
        const Setup *setup;
        Workpiece piece;
        double shallow = 0; ///< How much less deep than planned it may be, for its own blank was not certain.
    };

    Walk(const Model &model, const Job &job, const Box &whole, const Stop &stop) : model_(model), job_(job), whole_(whole), stop_(stop), part_(cut_of(model, job.body)), blank_(whole), outer_(whole) {}

    const std::vector<Taken> &taken() const { return taken_; }
    const std::vector<Done> &done() const { return done_; }
    /** How far the blank reaches at most. */
    const Box &outer() const { return outer_; }

    /** The blank as a setup finds it now. */
    Remaining left(const Setup &setup) const {
        Remaining result{.blank = outer_, .zero = job_.zero, .taken = taken_};
        const Face table = other(bit_side(setup));
        const auto [inner, why] = least_of(table);
        const double most = side_of(outer_, table);
        if (const double thinner = farther(table, most, inner); thinner > SAME) {
            const double thick = outer_.size().z;
            result.doubt = {.least = thick - thinner, .most = thick, .why = why};
            if (!on_table(table))
                side_of(result.blank, table) = inner;
        }
        if (result.zero.at)
            result.zero.at->z = std::clamp(whole_.low.z + job_.zero.at->z, result.blank.low.z, result.blank.high.z) - result.blank.low.z;
        return result;
    }

    std::optional<Workpiece> piece(const Setup &setup, const Remaining &left) {
        if (!body_)
            body_ = attach::bodies_of(model_)(job_.body);
        return body_ ? workpiece(body_, left.blank, left.frame(setup)) : std::nullopt;
    }

    /** Cuts a setup. */
    void cut(const Setup &setup) {
        const auto now = left(setup);
        auto own = piece(setup, now);
        if (!own)
            return;
        const bool uncertain = now.doubt && on_table(other(bit_side(setup)));
        done_.push_back({.setup = &setup, .piece = *std::move(own), .shallow = uncertain ? now.doubt->most - now.doubt->least : 0});
        lowered_[index(bit_side(setup))] |= may_lower(setup);
        // As long as no side can come off, there is no need to know the paths.
        if (lowered_[0] || lowered_[1])
            for (; worked_ < done_.size() && !stop_(); ++worked_)
                work(done_[worked_]);
    }

    /** What a probe meets in the blank from the side that is up in a setup; nothing while no paths were needed. */
    std::optional<Spot> at(const Setup &setup, Point place) const { return worked_ == 0 ? std::nullopt : std::optional(blank_.at(bit_side(setup), place)); }

    /** Whether the zero is measured from the side that lies on the table. */
    bool on_table(Face table) const { return job_.zero.at ? farther(table, whole_.low.z + job_.zero.at->z, side_of(outer_, table)) > -SAME : !job_.zero.top; }

  private:
    /** An operation that may take something off, and nobody knows whether it does. */
    struct Unsure {
        Face side;
        double to = 0;
        std::string why;
    };

    static std::size_t index(Face side) { return side == Face::top ? 0 : 1; }

    /** Whether all of the top may come off in a setup: where the part itself is as high as the blank, no cut does that. */
    bool may_lower(const Setup &setup) const {
        const Face side = bit_side(setup);
        return part_.problem.empty() && farther(side, side_of(outer_, side), side_of(part_.box, side)) > SAME &&
               std::ranges::any_of(setup.operations, [](const Operation &one) { return one.on && (one.type == "face" || one.type == "pocket"); });
    }

    const Material &material() {
        if (!material_)
            material_ = material_of(model_, eval::plan_of(model_), job_);
        return *material_;
    }

    void work(Done &one) {
        const Shop shop{.model = model_, .job = job_, .material = material(), .limits = {}, .store = paths(), .stop = stop_};
        for (const auto &operation : one.setup->operations) {
            if (!operation.on || !has_toolpath(operation.type))
                continue;
            const auto path = toolpath(shop, operation, one.piece);
            if (path.stopped)
                return;
            const auto *tool = tool_in(job_, operation.tool);
            if (path.progress != Progress::ready || !tool || !tool->bit) {
                doubt(one, operation, path.progress == Progress::needs_bit);
                continue;
            }
            blank_.cut(path.paths, *tool->bit, one.piece.frame, one.shallow);
            names_.push_back(name_in(operation, *one.setup));
            if (is_contour(operation) && path.tabs == 0 && frees(one.piece, operation))
                loose_ = names_.back();
            for (const Face side : {Face::top, Face::underside})
                if (lowered_[index(side)])
                    look(side, operation, *one.setup);
        }
    }

    /** Whether a contour goes through the blank all round the part. */
    bool frees(const Workpiece &piece, const Operation &operation) const {
        const auto chosen = chosen_by(piece, operation);
        return chosen && std::ranges::any_of(floors_of(job_, piece, operation, *chosen), [](const Floor &floor) {
                   return floor.through && std::ranges::any_of(floor.along, [](const auto &wanted) { return wanted.second == Side::outside; });
               });
    }

    /** Notes a cut that lies open to the side of the blank and has no path. */
    void doubt(const Done &one, const Operation &operation, bool no_bit) {
        const Face side = bit_side(*one.setup);
        const double part = side_of(part_.box, side);
        if ((operation.type != "face" && operation.type != "pocket") || farther(side, side_of(outer_, side), part) < SAME)
            return;
        std::optional<double> to;
        const auto chosen = chosen_by(one.piece, operation);
        const auto floors = chosen ? floors_of(job_, one.piece, operation, *chosen) : std::vector<Floor>{};
        for (const auto &floor : floors) {
            const bool open = std::ranges::any_of(floor.room.rings(), [](const Ring &ring) { return std::ranges::any_of(ring, [](const cutting::Piece &each) { return each.source == OPEN; }); });
            const double z = one.piece.frame.in_model({0, 0, floor.z}).z;
            if (open && (!to || farther(side, z, *to) < 0))
                to = z;
        }
        if (floors.empty())
            to = part;
        if (to)
            unsure_.push_back({.side = side, .to = farther(side, *to, part) > 0 ? *to : part, .why = name_in(operation, *one.setup) + (no_bit ? " has no bit yet" : " has no toolpath")});
    }

    /** Sees whether the last cut made a side of the whole blank lower, and which others it took for that. */
    void look(Face side, const Operation &operation, const Setup &setup) {
        auto &found = found_[index(side)];
        if (blank_.still_there(side, found))
            return;
        found = blank_.outermost(side);
        const double to = found.height, off = farther(side, side_of(outer_, side), to);
        if (off < SAME)
            return;
        side_of(outer_, side) = to;
        const auto enough = [&](const std::vector<bool> &counted) { return farther(side, blank_.outermost(side, counted).height, to) < SAME; };
        std::vector<bool> needed(blank_.cuts(), false);
        needed.back() = true;
        if (!enough(needed)) {
            needed.assign(needed.size(), true);
            for (std::size_t i = 0; i + 1 < needed.size() && !stop_(); ++i) {
                needed[i] = false;
                needed[i] = !enough(needed);
            }
        }
        Taken taken{.operation = operation.name, .setup = setup.name, .off = off};
        for (std::size_t i = 0; i + 1 < needed.size(); ++i)
            if (needed[i])
                taken.with.push_back(names_[i]);
        taken_.push_back(std::move(taken));
    }

    /** How far out a side reaches at least, as the blank may lie on it, and why that is less than it may be. */
    std::pair<double, std::string> least_of(Face side) const {
        const double most = side_of(outer_, side);
        if (!lowered_[index(side)])
            return {most, {}};
        const double part = side_of(part_.box, side);
        const auto whole = blank_.level(side, blank_.plan(), part);
        std::pair<double, std::string> result{whole.inner, "only a narrow rest or one edge of its underside is still that high, and it may not lie flat on it"};
        if (!whole.looked_at_all)
            result.second = "the setups before make too many small cuts to tell what is left";
        if (std::ranges::any_of(done_, [](const Done &one) { return one.shallow > 0; }))
            result.second = "it was not certain in a setup before either";
        const auto lower = [&](double to, const std::string &why) {
            if (farther(side, result.first, to) > SAME)
                result = {to, why};
        };
        if (!loose_.empty()) {
            cutting::Box part_plan;
            part_plan.add(Point{part_.box.low.x, part_.box.low.y});
            part_plan.add(Point{part_.box.high.x, part_.box.high.y});
            lower(blank_.level(side, part_plan, part).inner, loose_ + " cuts the part loose, and it is thinner than what is round it");
        }
        for (const auto &one : unsure_)
            if (one.side == side)
                lower(one.to, one.why);
        return farther(side, most, result.first) > SAME ? result : std::pair{most, std::string()};
    }

    const Model &model_;
    const Job &job_;
    const Box &whole_;
    const Stop &stop_;
    const Cut part_;
    std::shared_ptr<const attach::Body> body_;
    std::optional<Material> material_;
    CutBlank blank_;
    Box outer_;
    std::array<bool, 2> lowered_ = {}; ///< Whether a side may have come off.
    std::array<Outermost, 2> found_ = {}; ///< Where a side was seen to reach as far out as it does.
    std::vector<Done> done_;
    std::size_t worked_ = 0;           ///< Of how many of them the paths are cut.
    std::vector<std::string> names_;   ///< Of the cuts.
    std::vector<Taken> taken_;
    std::vector<Unsure> unsure_;
    std::string loose_;                ///< The cut that frees the part.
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

const std::string ELSEWHERE = " Choose another place for the zero, or put it at the underside.";

/** The cut of a setup before that took away what the zero is measured on; empty when that is still there. */
std::string zero_gone(const Job &job, const Remaining &now, const Setup &setup, const Walk &walk) {
    const auto frame = now.frame(setup);
    const Face up = bit_side(setup), table = other(up);
    const double top = side_of(now.blank, up);
    if (std::abs(frame.origin.z - top) > SAME) { // at the underside, or on a side
        const bool on_rest = now.doubt && job.zero.at && !walk.on_table(table) && std::abs(frame.origin.z - side_of(now.blank, table)) < SAME;
        return on_rest ? "The zero is on a part of the blank that the setups before may cut away." + ELSEWHERE : std::string();
    }
    for (const auto &one : walk.done())
        for (const auto &operation : one.setup->operations) {
            const auto &piece = one.piece;
            const auto at = piece.frame.in_machine(frame.origin);
            const auto down = cut_at(job, piece, operation, {at.x, at.y});
            const bool same_side = bit_side(*one.setup) == up;
            if (down && (same_side ? *down < piece.frame.in_machine({0, 0, top}).z - SAME : *down <= piece.blank_bottom + SAME))
                return "The zero is on the top of the blank, and " + name_in(operation, *one.setup) + " cuts the blank away there." + ELSEWHERE;
        }
    // Cuts from both sides can meet, and a cut that is not certain can leave less than the top.
    const auto spot = walk.at(setup, {frame.origin.x, frame.origin.y});
    if (spot && (spot->may_be_gone || farther(up, top, spot->level.inner) > SAME))
        return "The zero is on the top of the blank, and the setups before may cut the blank away there." + ELSEWHERE;
    return {};
}

/** What becomes of the tabs of the setups before when the side that they are on comes off. */
void look_at_tabs(const Model &model, const Job &job, const Walk &walk, const Setup &setup, std::vector<std::string> &notes) {
    const Face side = bit_side(setup);
    const auto &last = walk.taken().back().operation;
    for (const auto &[one, piece, shallow] : walk.done()) {
        if (bit_side(*one) == side)
            continue;
        const double off = piece.frame.in_machine({0, 0, side_of(walk.outer(), side)}).z - piece.blank_bottom;
        for (const auto &operation : one->operations) {
            const auto chosen = is_contour(operation) && off > SAME ? chosen_by(piece, operation) : std::nullopt;
            const auto wish = tabs_in(operation.settings, piece.blank_top - piece.blank_bottom);
            if (!chosen || wish.count == 0 || std::ranges::none_of(floors_of(job, piece, operation, *chosen), &Floor::through))
                continue;
            const auto name = name_in(operation, *one);
            notes.push_back(wish.height - off < SAME ? last + " takes off the tabs of " + name + ", and what they hold comes loose. Cut the outline in the last setup."
                                                     : last + " leaves only " + stock::length_text(wish.height - off, model.units) + " of the height of the tabs of " + name + ".");
        }
    }
}

/** Several things one after the other, as people write them. */
std::string listed(const std::vector<std::string> &all) {
    std::string result;
    for (std::size_t i = 0; i < all.size(); ++i)
        result += (i == 0 ? "" : i + 1 < all.size() ? ", " : " and ") + all[i];
    return result;
}

} // namespace

bool never_stop() { return false; }

Remaining remaining(const Model &model, const Job &job, const Box &whole, const Setup &setup, const Stop &stop) {
    Walk walk(model, job, whole, stop);
    for (const auto &one : job.setups) {
        if (one.id == setup.id || stop())
            break;
        walk.cut(one);
    }
    return walk.left(setup);
}

// trace: R-CAM-040.C7, R-CAM-040.C9
std::string cut_first(const Remaining &left, Units units) {
    const auto length = [&](double mm) { return stock::length_text(mm, units); };
    std::string result;
    if (!left.taken.empty()) {
        std::vector<std::string> all;
        for (const auto &one : left.taken) {
            auto names = one.with;
            names.push_back(one.operation + " in setup " + one.setup);
            if (constexpr std::size_t MOST_NAMED = 4; names.size() > MOST_NAMED) {
                const auto more = names.size() - MOST_NAMED + 1;
                names.resize(MOST_NAMED - 1);
                names.push_back(std::to_string(more) + " more cuts");
            }
            all.push_back(listed(names) + (one.with.empty() ? " takes " : " together take ") + length(one.off));
        }
        result = "Cut first what comes before: " + listed(all) + " off the blank. ";
    }
    const auto counted = length(left.blank.size().z);
    if (left.doubt) {
        const bool thick = left.blank.size().z > left.doubt->most - SAME;
        return result + "How thick the blank is now is not certain: " + left.doubt->why + ". This setup counts on " + counted + (thick ? ", and it may be only " + length(left.doubt->least) : ", and it may be up to " + length(left.doubt->most)) +
               ". Measure it before you cut.";
    }
    return result.empty() ? result : result + "This setup counts on the " + counted + " that are left.";
}

// trace: R-CAM-040.C7, R-CAM-040.C8, R-CAM-040.C9
std::vector<std::string> notes_of(const Model &model, const Job &job, const Box &whole, const Setup &setup, const Stop &stop) {
    const auto own = std::ranges::find(job.setups, setup.id, &Setup::id);
    if (own == job.setups.end())
        return {};
    std::vector<std::string> notes;
    if (auto uncut = uncut_reliefs(model, job.body); !uncut.empty())
        notes.push_back(std::move(uncut));
    if (own == job.setups.begin())
        return notes;
    Walk walk(model, job, whole, stop);
    for (auto one = job.setups.begin(); one != own; ++one)
        walk.cut(*one);
    const auto left = walk.left(setup);
    if (auto first = cut_first(left, model.units); !first.empty())
        notes.push_back(std::move(first));
    if (auto gone = zero_gone(job, left, setup, walk); !gone.empty())
        notes.push_back(std::move(gone));
    const auto known = walk.taken().size();
    walk.cut(setup);
    if (walk.taken().size() > known)
        look_at_tabs(model, job, walk, setup, notes);
    return notes;
}

// trace: R-CAM-040.C6
std::optional<Workpiece> workpiece_in(const Model &model, const Job &job, const Setup &setup, const Stop &stop) {
    const auto placed = place(model, job.body, job.blank);
    auto body = placed.problem.empty() ? attach::bodies_of(model)(job.body) : nullptr;
    if (!body)
        return {};
    const auto left = remaining(model, job, *placed.blank, setup, stop);
    return workpiece(std::move(body), left.blank, left.frame(setup));
}

} // namespace core::cam
