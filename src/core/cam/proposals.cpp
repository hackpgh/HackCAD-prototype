#include "core/cam/proposals.h"

#include "core/attach/part_name.h"
#include "core/cam/order.h"
#include "core/cam/toolpath.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <map>
#include <numbers>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

/** Heights this close are the same, in mm. */
constexpr double LEVEL = 1e-3;
/** The radius of the small bit that a shape is tried with: where not even this one gets, nothing is proposed. */
constexpr double TRIED = 0.5;

/** The steps of a part, by ID. */
using Steps = std::map<std::string, const Feature *, std::less<>>;

/** A name of a face taken apart: the step that made it first, before any copies, and what the face is there. */
struct Made {
    const Feature *step = nullptr;
    std::string role;
};

Made made_by(const Steps &steps, std::string_view path) {
    Made made;
    int depth = 0;
    std::size_t from = 0;
    for (std::size_t i = 0; i <= path.size(); ++i) {
        const char c = i < path.size() ? path[i] : '/';
        depth += c == '(' ? 1 : c == ')' ? -1 : 0;
        if (c != '/' || depth)
            continue;
        const auto word = path.substr(from, i - from);
        if (const auto found = steps.find(word); found != steps.end())
            made.step = found->second;
        made.role = word;
        from = i + 1;
    }
    return made;
}

std::string setting(const Feature &step, const char *name) {
    const auto found = step.params.find(name);
    const auto *word = found == step.params.end() ? nullptr : found->second.as<std::string>();
    return word ? *word : std::string();
}

/** Reads the faces of the body one after the other and puts them with the operation that cuts them. */
class Reading {
  public:
    Reading(const Model &model, const Job &job, const Workpiece &piece) : piece_(piece), body_(job.body) {
        for (const auto &part : model.parts)
            for (const auto &step : part->features)
                steps_.emplace(step->id, step.get());
        for (const auto &setup : job.setups)
            for (const auto &operation : setup.operations)
                for (const auto &one : operation.geometry)
                    if (const auto name = attach::part_name_from(one.member("face")))
                        cut_.emplace(rank_of(operation), name->path);
    }

    void read(bool last, bool only, bool blank_is_larger) {
        for (std::uint32_t face = 1; face <= piece_.faces.size(); ++face)
            look_at(face);
        for (const auto &round : rounds_of(piece_))
            if (!round.outer)
                opening(round);
            else if (last && blank_is_larger && (!only || other_side_.empty()))
                add(nullptr, "Outline", "contour", round.walls, {.side = "outside", .need = {}});
    }

    Proposals result() {
        Proposals result{.operations = {}, .other_side = std::move(other_side_)};
        for (auto &one : found_) {
            if (!is_reached(one))
                continue;
            for (const auto face : one.faces)
                if (const auto name = piece_.body->name_of(kernel::Part::face, face, body_))
                    one.operation.geometry.push_back(json::Value{json::Object{{"face", attach::to_json(*name)}}});
            if (!one.operation.geometry.empty())
                result.operations.insert(result.operations.begin() + static_cast<std::ptrdiff_t>(place_for(result.operations, one.operation)), std::move(one.operation));
        }
        return result;
    }

  private:
    struct More {
        std::string side = {};
        json::Object need = {};
    };
    struct Found {
        const Feature *step;
        Operation operation;
        std::vector<std::uint32_t> faces;
    };

    Made maker_of(std::uint32_t face) const {
        for (const auto &path : piece_.body->index.faces().at(face - 1))
            if (auto made = made_by(steps_, path); made.step)
                return made;
        return {};
    }

    /** Whether an operation of the job cuts a face already, in the way of this one. */
    bool is_cut(const Operation &operation, std::uint32_t face) const {
        const int rank = rank_of(operation);
        return std::ranges::any_of(piece_.body->index.faces().at(face - 1), [&](const std::string &path) { return cut_.contains({rank, path}); });
    }

    void add(const Feature *step, const std::string &word, const std::string &type, const std::vector<std::uint32_t> &faces, More more) {
        Operation operation{.id = {}, .name = step ? word + " (" + step->name + ")" : word, .type = type, .geometry = {}, .tool = {}, .settings = {}, .need = std::move(more.need)};
        if (!more.side.empty())
            operation.settings.emplace("side", json::Value{std::move(more.side)});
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
            if (rims.closed_above && !is_cut(like("drill"), face))
                look_down(step);
            else if (!rims.closed_above)
                add(&step, "Holes", "drill", {face}, {.side = {}, .need = need_of_hole(rims.high)});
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

    static json::Object need_of_hole(double diameter) {
        return diameter > 0 ? json::Object{{"hole", json::Value{std::round(diameter * 1e6) / 1e6}}} : json::Object{};
    }

    /** An operation of a type, to ask whether the job has one like it. */
    static Operation like(const char *type) { return {.id = {}, .name = {}, .type = type, .geometry = {}, .tool = {}, .settings = {}}; }

    void opening(const Round &round) {
        for (const auto face : round.walls) {
            const auto [step, role] = maker_of(face);
            if (!step || step->type == "artwork" || (step->type == "hole" && setting(*step, "kind") != "slot"))
                continue;
            return add(step, "Opening", "contour", {face}, {.side = "inside", .need = {}});
        }
    }

    // trace: R-CAM-009.C5
    /** Only what the bit gets to from above without cutting into something that stays. */
    bool is_reached(Found &one) {
        if (!has_toolpath(one.operation.type))
            return true;
        std::erase_if(one.faces, [&](std::uint32_t face) { return !room_of(one.operation, piece_, {.faces = {face}, .edges = {}}, TRIED).problem.empty(); });
        return !one.faces.empty();
    }

    const Workpiece &piece_;
    std::string body_;
    Steps steps_;
    std::set<std::pair<int, std::string>> cut_; ///< The rank of an operation of the job, and the name of a face that it cuts.
    std::vector<Found> found_;
    std::vector<std::string> other_side_;
};

} // namespace

// trace: R-CAM-009.C1
Proposals proposals(const Model &model, const Job &job, const Setup &setup, const Workpiece &piece) {
    Reading reading(model, job, piece);
    // A blank of the size of the part has nothing around it to cut away.
    const bool larger = job.blank.kind != "margin" || job.blank.margin > LEVEL;
    reading.read(&setup == &job.setups.back(), job.setups.size() == 1, larger);
    return reading.result();
}

} // namespace core::cam
