/**
 * @file
 * The steps of shells and drafts (R-FEAT-013 to R-FEAT-015).
 *
 * The faces a shell makes are named after the face of the body they lie under: `shell-1/(extrude-1/line-2/side)/inside`,
 * `/outside` of a wall made outwards, `/rim` where an open face was, and of two layers `/liner-out`, `/liner-in` and
 * `/liner-rim`. A rib is named after its place in the row and the side of it: `shell-1/(rib2)/side3`. A face that a draft
 * leans keeps its name (R-FEAT-015 C5).
 */
#include "core/eval/model_shells.h"

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/eval/model_steps.h"
#include "core/json.h"
#include "core/kernel/face.h"
#include "core/kernel/shells.h"
#include "core/naming/names.h"
#include "core/naming/words.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_shells {
namespace {

using kernel::Error;
using kernel::Failure;
using kernel::From;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::value;

/** The first name of a face of the body before, from 1; empty when it has none. */
std::string name_of(const Solid &body, std::uint32_t face) {
    return face >= 1 && face <= body.faces.size() && !body.faces[face - 1].empty() ? body.faces[face - 1].front() : std::string();
}

/** A face of the body before in people's words, or `here`. */
std::string where(const Solid &body, std::uint32_t face) {
    const auto name = name_of(body, face);
    return name.empty() ? std::string("here") : "at " + naming::words(kernel::Part::face, name);
}

/** The failure with the face it is about in people's words in place of `here` (R-FEAT-013 C3). */
Failure told(Failure failure, const Solid &body) {
    if (failure.part == 0 || (failure.error != Error::wall_too_thick && failure.error != Error::layers_do_not_fit))
        return failure;
    if (const auto at = failure.reason.find(" here"); at != std::string::npos)
        failure.reason.replace(at + 1, 4, where(body, failure.part));
    return failure;
}

/** What a face that a shell made is, by the role the kernel gives it. */
std::string_view role_of(std::uint32_t role, bool outside) {
    switch (role) {
    case kernel::hollow_wall: return outside ? "outside" : "inside";
    case kernel::hollow_rim: return "rim";
    case kernel::hollow_liner_out: return "liner-out";
    case kernel::hollow_liner_in: return "liner-in";
    case kernel::hollow_liner_rim: return "liner-rim";
    default: return {};
    }
}

/** The names of the faces after a shell. */
naming::FaceNames names_after(const Inputs &in, const std::vector<std::vector<From>> &history) {
    const auto &body = *in.body;
    const bool outside = reference(in.step, "side") == "outside";
    naming::FaceNames all(history.size());
    for (std::size_t i = 0; i < history.size(); ++i) {
        auto &names = all[i];
        for (const auto &from : history[i]) {
            if (from.what == From::What::piece) {
                names.push_back(naming::made_from(in.step.id, "rib" + std::to_string(from.operand + 1), "side" + std::to_string(from.number)));
                continue;
            }
            if (from.what != From::What::face || from.number < 1 || from.number > body.faces.size())
                continue;
            const auto role = role_of(from.operand, outside);
            if (role.empty()) {
                const auto &kept = body.faces[from.number - 1];
                names.insert(names.end(), kept.begin(), kept.end());
            } else if (const auto under = name_of(body, from.number); !under.empty()) {
                names.push_back(naming::made_from(in.step.id, under, role));
            }
        }
        std::sort(names.begin(), names.end());
        names.erase(std::unique(names.begin(), names.end()), names.end());
    }
    return all;
}

/** The numbers of some picks, each once. */
std::vector<std::uint32_t> numbers_of(const Inputs &in, std::size_t from, std::size_t to) {
    std::set<std::uint32_t> faces;
    for (std::size_t i = from; i < to && i < in.picks.size(); ++i)
        faces.insert(in.picks[i].numbers.begin(), in.picks[i].numbers.end());
    return {faces.begin(), faces.end()};
}

/** A whole number setting from 0, or nothing. */
std::optional<int> whole(double number, int most) {
    if (!(number >= 0 && number <= most) || number != std::floor(number))
        return std::nullopt;
    return static_cast<int>(number);
}

/** The plane of a face that a draft picks, in the direction it pulls; or of the origin plane it names. */
kernel::Result<kernel::Plane> pull_plane(const Inputs &in, std::size_t pull) {
    const auto &step = in.step;
    const auto given = reference(step, "pull");
    if (given != "face")
        return core::attach::origin_plane(given, value(step, "offset"));
    const auto flat = kernel::flat_face(in.body->shape, numbers_of(in, pull, pull + 1));
    if (!flat)
        return Failure{Error::bad_input, "The face that gives the pull direction is not flat."};
    auto plane = flat->plane;
    plane.normal = {-plane.normal.x, -plane.normal.y, -plane.normal.z}; // into the body: away from the mould half there
    return plane;
}

/** Why a draft cannot lean its faces, each named (R-FEAT-015 C4). */
Failure undraftable(Failure failure, const Solid &body, const kernel::Draft &how) {
    if (failure.error != Error::cannot_draft)
        return failure;
    const auto faces = kernel::undraftable(body.shape, how);
    std::vector<std::uint32_t> named = faces && !faces->empty() ? *faces : std::vector<std::uint32_t>{failure.part};
    std::string list;
    for (const auto face : named) {
        const auto name = name_of(body, face);
        list += (list.empty() ? "" : ", ") + (name.empty() ? std::string("a face") : naming::words(kernel::Part::face, name));
    }
    failure.reason = (named.size() == 1 ? "This face cannot lean against the pull direction: " : "These faces cannot lean against the pull direction: ") +
                     list + ".";
    return failure;
}

/** Takes a face of the body named in a setting as a pick; false and refused when it is no face of it. */
bool take_face(Step &step, const json::Value &entry, naming::Takes takes) {
    const auto face = core::attach::part_name_from(&entry);
    if (!face) {
        refuse(step, Error::bad_input, "A face is not named as {\"feature\", \"path\"}.");
        return false;
    }
    if (step.references["body"].empty())
        step.references["body"] = face->feature;
    if (step.references["body"] != face->feature) {
        refuse(step, Error::bad_input, "Its faces are on different bodies.");
        return false;
    }
    step.picks.push_back({kernel::Part::face, face->path, face->seen ? std::optional<naming::Fingerprint>(*face->seen) : std::nullopt, takes});
    return true;
}

/** The faces of a list setting as picks; false when one is not a face. */
bool take_faces(Step &step, const json::Object &params, const char *name) {
    const auto found = params.find(name);
    const auto *list = found == params.end() ? nullptr : found->second.as<json::Array>();
    for (const auto &entry : list ? *list : json::Array{})
        if (!take_face(step, entry, naming::Takes::several))
            return false;
    return true;
}

/** A yes-or-no setting. */
bool yes(const json::Object &params, const char *name) {
    const auto found = params.find(name);
    const auto *on = found == params.end() ? nullptr : found->second.as<bool>();
    return on && *on;
}

} // namespace

kernel::Result<Solid> shell(const Inputs &in) {
    if (!in.body)
        return Failure{Error::bad_input, "There is no body before it."};
    const auto &step = in.step;
    kernel::Hollow how{.open = numbers_of(in, 0, in.picks.size()),
                       .wall = value(step, "wall"),
                       .outside = reference(step, "side") == "outside",
                       .gap = 0,
                       .liner = 0,
                       .ribs = 0};
    if (reference(step, "layers") == "2") {
        const auto ribs = whole(value(step, "ribs"), kernel::MOST_RIBS);
        if (!ribs)
            return Failure{Error::bad_input, "A shell of two layers has from 0 to " + std::to_string(kernel::MOST_RIBS) + " ribs."};
        how.gap = value(step, "gap");
        how.liner = value(step, "liner");
        how.ribs = *ribs;
    }
    const auto made = kernel::hollow(in.body->shape, how);
    if (!made)
        return told(made.failure(), *in.body);
    return Solid{made->shape, names_after(in, made->faces), in.body->tolerance};
}

kernel::Result<Solid> draft(const Inputs &in) {
    if (!in.body)
        return Failure{Error::bad_input, "There is no body before it."};
    const auto &step = in.step;
    const auto count = static_cast<std::size_t>(std::stoul("0" + reference(step, "faces")));
    const auto pull = pull_plane(in, count);
    if (!pull)
        return pull.failure();
    kernel::Draft how{.faces = numbers_of(in, 0, count), .neutral = *pull, .angle = value(step, "angle")};
    if (reference(step, "neutral") == "face") {
        const auto pieces = numbers_of(in, in.picks.size() - 1, in.picks.size());
        const auto neutral = kernel::flat_face(in.body->shape, pieces);
        if (!neutral)
            return Failure{Error::bad_input, "The face that gives the neutral plane is not flat."};
        how.neutral.origin = neutral->plane.origin;
    }
    if (reference(step, "flip") == "yes") // R-FEAT-015 C3: the arrow turned
        how.neutral.normal = {-how.neutral.normal.x, -how.neutral.normal.y, -how.neutral.normal.z};
    const auto made = kernel::draft(in.body->shape, how);
    if (!made)
        return undraftable(made.failure(), *in.body, how);
    return Solid{made->shape, naming::follow(made->faces, {&in.body->faces}), in.body->tolerance};
}

void read_shell(Step &step, const core::Feature &feature, const core::Model &, const Plan &, std::string_view) {
    const auto &params = feature.params;
    if (const auto *body = text_of(params, "body"))
        step.references["body"] = *body;
    if (!take_faces(step, params, "faces"))
        return;
    if (step.references["body"].empty())
        return refuse(step, Error::bad_input, "It names no body to hollow.");
    const auto *side = text_of(params, "side");
    if (side && *side == "outside")
        step.references["side"] = "outside";
    const auto layers = params.find("layers");
    const auto *two = layers == params.end() ? nullptr : layers->second.as<double>();
    if (two && *two == 2) {
        step.references["layers"] = "2";
        if (!step.values.contains("gap") || !step.values.contains("liner"))
            return refuse(step, Error::bad_input, "A shell of two layers needs a gap and a liner.");
    }
}

void read_draft(Step &step, const core::Feature &feature, const core::Model &, const Plan &, std::string_view) {
    const auto &params = feature.params;
    if (!take_faces(step, params, "faces"))
        return;
    const auto count = step.picks.size();
    if (count == 0)
        return refuse(step, Error::bad_input, "It names no face to lean.");
    step.references["faces"] = std::to_string(count);
    if (const auto pull = params.find("pull"); pull != params.end()) {
        if (!take_face(step, pull->second, naming::Takes::plane))
            return;
        step.references["pull"] = "face";
    } else if (const auto *plane = text_of(params, "plane")) {
        step.references["pull"] = *plane;
        const auto offset = params.find("offset");
        const auto *number = offset == params.end() ? nullptr : offset->second.as<double>();
        step.values["offset"] = number ? *number : 0;
    } else {
        return refuse(step, Error::bad_input, "It has no pull direction: a face or a plane.");
    }
    if (const auto neutral = params.find("neutral"); neutral != params.end()) {
        if (!take_face(step, neutral->second, naming::Takes::plane))
            return;
        step.references["neutral"] = "face";
    }
    if (yes(params, "flip"))
        step.references["flip"] = "yes";
}

std::optional<double> through_layers(const Plan &plan, std::string_view body) {
    const auto *found = body_in(plan, body);
    if (!found)
        return std::nullopt;
    for (auto step = found->steps.rbegin(); step != found->steps.rend(); ++step)
        if (step->type == "shell" && !step->suppressed && reference(*step, "layers") == "2")
            return value(*step, "wall") + value(*step, "gap") + value(*step, "liner");
    return std::nullopt;
}

} // namespace eval::model_shells
