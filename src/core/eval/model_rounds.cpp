/**
 * @file
 * The steps of fillets and chamfers with edge groups (R-FEAT-010 to R-FEAT-012).
 *
 * The faces they make are named after the edge that was picked, whatever its number today: `fillet-1/(a+b)/round`, of a
 * chamfer `/bevel`; a face along an edge that goes on from a picked one is named after that edge, and one at a corner where
 * rounds meet after the corner: `/corner`.
 */
#include "core/eval/model_rounds.h"

#include "core/attach/body.h"
#include "core/eval/model_steps.h"
#include "core/json.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/rounds.h"
#include "core/naming/names.h"
#include "core/naming/reference.h"
#include "core/naming/words.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_rounds {
namespace {

using kernel::Error;
using kernel::Failure;
using model_steps::reference;
using model_steps::refuse;
using model_steps::value;

constexpr std::string_view LETTERS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

/** A length as people read it: `1.5 mm`. */
std::string mm(double length) {
    char text[32];
    std::snprintf(text, sizeof text, "%.4g mm", length);
    return text;
}

/** The letter of each pick of the step. */
std::string letters_of(const Step &step) { return reference(step, "groups"); }

/** The edges of some picks as they are on a body now: the numbers of each pick, in the order of `picks`. */
using Numbers = std::vector<std::vector<std::uint32_t>>;

/** Of each edge of a chamfer group the face that carries its first distance: the face most of them touch (R-FEAT-011 C3). */
std::map<std::uint32_t, std::uint32_t> first_faces(const naming::Index &names, const std::vector<std::uint32_t> &edges, bool flip) {
    const auto &anatomy = names.anatomy();
    std::map<std::uint32_t, int> touched;
    for (const auto edge : edges)
        if (edge >= 1 && edge <= anatomy.edges.size()) {
            ++touched[anatomy.edges[edge - 1].first];
            ++touched[anatomy.edges[edge - 1].second];
        }
    touched.erase(0);
    std::vector<std::uint32_t> faces;
    for (const auto &[face, count] : touched)
        faces.push_back(face);
    const auto looks = kernel::looks(names.shape(), kernel::Part::face, faces);
    // The face most edges touch; of those the one that faces up most, then the first.
    std::uint32_t best = 0;
    double best_up = -2;
    int best_count = 0;
    for (std::size_t i = 0; i < faces.size(); ++i) {
        const auto &direction = looks ? (*looks)[i].direction : std::nullopt;
        const double up = direction ? direction->z : -1;
        const int count = touched[faces[i]];
        if (count > best_count || (count == best_count && up > best_up + 1e-9)) {
            best = faces[i];
            best_up = up;
            best_count = count;
        }
    }
    std::map<std::uint32_t, std::uint32_t> first;
    for (const auto edge : edges) {
        if (edge < 1 || edge > anatomy.edges.size())
            continue;
        const auto &sides = anatomy.edges[edge - 1];
        const bool on_best = sides.first == best || sides.second == best;
        const auto chosen = on_best ? best : sides.first;
        const auto other = chosen == sides.first ? sides.second : sides.first;
        first[edge] = flip && other != 0 ? other : chosen;
    }
    return first;
}

/** The failure of a size with the edge in people's words and a size that may fit (R-FEAT-012 C3, SCR-MODEL-06 S2, S3). */
Failure told(Failure failure, const naming::Index &names, const std::vector<kernel::EdgeSize> &sizes) {
    if (failure.part == 0 || (failure.error != Error::too_large && failure.error != Error::cannot_round))
        return failure;
    const auto path = names.path(kernel::Part::edge, failure.part);
    const auto words = path.empty() ? std::string("this edge") : naming::words(kernel::Part::edge, path);
    if (failure.error == Error::cannot_round) {
        failure.reason = "This edge cannot be rounded: " + words + ".";
        return failure;
    }
    const double room = failure.value.value_or(0);
    const double fits = std::floor(room / 2 * 10) / 10;
    const auto asked = std::ranges::find_if(sizes, [&](const kernel::EdgeSize &one) { return one.edge == failure.part; });
    failure.reason = "Too large for this edge: " + (asked == sizes.end() ? std::string() : mm(asked->size) + " on ") + words +
                     ", which has room for " + mm(room) + " beside it." + (fits > 0.001 ? " Try " + mm(fits) + "." : "");
    return failure;
}

/** What tests put in the place of the kernel for a smooth blend; null for the kernel. */
Blend &blend_hook() {
    static Blend hook;
    return hook;
}

/** How one operation works on its edges: rounds of one radius, rounds of several radii blended together, or bevels. */
enum class How { round, blend, bevel };

/** Rounds or bevels some picks of the step on a body in one operation, and names what it made. */
kernel::Result<Solid> one_go(const Inputs &in, const Solid &body, const naming::Index &names, const std::vector<std::size_t> &picks,
                             const Numbers &numbers, How how) {
    const bool round = how != How::bevel;
    const auto letters = letters_of(in.step);
    const auto flips = reference(in.step, "flip");
    std::vector<kernel::EdgeSize> sizes;
    std::map<char, std::vector<std::uint32_t>> group_edges;
    for (std::size_t i = 0; i < picks.size(); ++i)
        for (const auto edge : numbers[i])
            group_edges[letters[picks[i]]].push_back(edge);
    for (const auto &[letter, edges] : group_edges) {
        const std::string l(1, letter);
        const auto faces = round ? std::map<std::uint32_t, std::uint32_t>{} : first_faces(names, edges, flips.find(letter) != std::string::npos);
        const auto type = reference(in.step, "type");
        for (const auto edge : edges)
            sizes.push_back({.edge = edge,
                             .size = value(in.step, "size" + l),
                             .size2 = type == "two" ? value(in.step, "size2" + l) : 0,
                             .angle = type == "angle" ? value(in.step, "angle" + l) : 0,
                             .face = faces.contains(edge) ? faces.at(edge) : 0});
    }
    const auto made = how == How::blend && blend_hook() ? blend_hook()(body.shape, sizes)
                      : round                       ? kernel::round_sized(body.shape, sizes)
                                                    : kernel::bevel_sized(body.shape, sizes);
    if (!made)
        return told(made.failure(), names, sizes);
    const auto role = round ? "round" : "bevel";
    return Solid{made->shape, naming::follow(made->faces, {&body.faces}, [&](const kernel::From &from) {
                     if (from.what == kernel::From::What::corner)
                         return naming::made_from(in.step.id, names.path(kernel::Part::corner, from.number), "corner");
                     auto name = names.path(kernel::Part::edge, from.number); // of one that goes on from a picked edge
                     for (std::size_t i = 0; i < picks.size(); ++i)
                         if (std::count(numbers[i].begin(), numbers[i].end(), from.number) > 0)
                             name = in.step.picks[picks[i]].path;
                     return name.empty() ? std::string() : naming::made_from(in.step.id, name, role);
                 }),
                 body.tolerance};
}

/** The numbers of all picks as the evaluator found them. */
Numbers found(const Inputs &in, const std::vector<std::size_t> &picks) {
    Numbers numbers;
    for (const auto pick : picks)
        numbers.push_back(in.picks[pick].numbers);
    return numbers;
}

/** All picks, in their order. */
std::vector<std::size_t> every(const Inputs &in) {
    std::vector<std::size_t> all(in.picks.size());
    for (std::size_t i = 0; i < all.size(); ++i)
        all[i] = i;
    return all;
}

/** The groups one radius after the other, the largest first (R-FEAT-012 C2): standard corners. */
kernel::Result<Solid> by_radius(const Inputs &in) {
    const auto letters = letters_of(in.step);
    std::map<double, std::vector<std::size_t>, std::greater<>> stages;
    for (std::size_t i = 0; i < in.picks.size() && i < letters.size(); ++i)
        stages[value(in.step, std::string("size") + letters[i])].push_back(i);
    Solid body = *in.body;
    bool first = true;
    for (const auto &[radius, picks] : stages) {
        if (first) {
            auto made = one_go(in, body, *in.names, picks, found(in, picks), How::round);
            if (!made)
                return made;
            body = std::move(*made);
            first = false;
            continue;
        }
        // The edges of the smaller rounds are found again on what the larger ones left.
        const auto names = naming::Index::of(body.shape, std::make_shared<const naming::FaceNames>(body.faces));
        if (!names)
            return names.failure();
        Numbers numbers;
        for (const auto pick : picks) {
            const auto outcome = naming::resolve(*names, in.step.picks[pick]);
            if (!outcome)
                return outcome.failure();
            if (outcome->state == naming::Outcome::State::lost)
                return Failure{Error::lost_reference, "An edge of group " + std::string(1, letters[pick]) +
                                                          " is not there any longer after the larger rounds."};
            numbers.push_back(outcome->numbers);
        }
        auto made = one_go(in, body, *names, picks, numbers, How::round);
        if (!made)
            return made;
        body = std::move(*made);
    }
    return body;
}

/** Why the step cannot be computed at all; nothing when it can. */
std::optional<Failure> unusable(const Inputs &in) {
    if (!in.body || !in.names)
        return Failure{Error::bad_input, "There is no body before it."};
    if (in.picks.empty())
        return Failure{Error::bad_input, "No edge is chosen."};
    if (letters_of(in.step).size() != in.picks.size())
        return Failure{Error::bad_input, "Its edges and their groups do not match."};
    return std::nullopt;
}

/** The size a group takes from the group named in its `same`, through as many as there are (R-FEAT-010 C3); empty for a cycle. */
std::string root_of(const std::map<std::string, std::string> &same, const std::string &letter) {
    std::string at = letter;
    std::set<std::string> seen{at};
    while (same.contains(at) && !same.at(at).empty()) {
        at = same.at(at);
        if (!seen.insert(at).second)
            return {};
    }
    return at;
}

/** A number setting of a feature, if it has one. */
std::optional<double> number_of(const json::Object &params, const std::string &name) {
    const auto found = params.find(name);
    const auto *number = found == params.end() ? nullptr : found->second.as<double>();
    return number ? std::optional(*number) : std::nullopt;
}

/** A yes-or-no setting of a feature, or `otherwise`. */
bool yes(const json::Value *value, bool otherwise) {
    const auto *on = value ? value->as<bool>() : nullptr;
    return on ? *on : otherwise;
}

} // namespace

void set_blend(Blend blend) { blend_hook() = std::move(blend); }

std::vector<std::string> size_names() {
    std::vector<std::string> names;
    for (const auto *prefix : {"size", "size2"})
        for (const char letter : LETTERS)
            names.push_back(prefix + std::string(1, letter));
    return names;
}

kernel::Result<Solid> fillet(const Inputs &in) {
    if (const auto wrong = unusable(in))
        return *wrong;
    std::set<double> radii;
    for (const char letter : letters_of(in.step))
        radii.insert(value(in.step, std::string("size") + letter));
    if (reference(in.step, "corners") != "smooth" || radii.size() == 1)
        return by_radius(in);
    auto made = one_go(in, *in.body, *in.names, every(in), found(in, every(in)), How::blend);
    if (made || made.failure().error == Error::too_large)
        return made;
    // R-FEAT-012 C4: a blend of its own, so that the standard corners can be offered.
    const auto standard = by_radius(in);
    if (!standard)
        return standard;
    return Failure{Error::blend_failed, "The corners where these rounds meet cannot be blended into one face."};
}

kernel::Result<Solid> chamfer(const Inputs &in) {
    if (const auto wrong = unusable(in))
        return *wrong;
    return one_go(in, *in.body, *in.names, every(in), found(in, every(in)), How::bevel);
}

void read_rounds(Step &step, const core::Feature &feature, const core::Model &, const Plan &, std::string_view) {
    const auto &params = feature.params;
    const auto given = params.find("groups");
    const auto *groups = given == params.end() ? nullptr : given->second.as<json::Array>();
    if (!groups || groups->empty())
        return refuse(step, Error::bad_input, "It has no group of edges.");
    std::string letters, flips;
    std::map<std::string, std::string> same;
    std::vector<std::string> order;
    for (const auto &group : *groups) {
        const auto *letter_value = group.member("letter");
        const auto *letter = letter_value ? letter_value->as<std::string>() : nullptr;
        if (!letter || letter->size() != 1 || LETTERS.find(*letter) == std::string_view::npos || same.contains(*letter))
            return refuse(step, Error::bad_input, "Each group needs a letter of its own from A to Z.");
        const auto *takes = group.member("same");
        const auto *from = takes ? takes->as<std::string>() : nullptr;
        same[*letter] = from ? *from : std::string();
        order.push_back(*letter);
        if (yes(group.member("flip"), false))
            flips += *letter;
        const auto *edges_value = group.member("edges");
        const auto *edges = edges_value ? edges_value->as<json::Array>() : nullptr;
        for (const auto &edge : edges ? *edges : json::Array{}) {
            const auto name = core::attach::part_name_from(&edge);
            if (!name)
                return refuse(step, Error::bad_input, "An edge of group " + *letter + " is not {feature, path}.");
            if (step.references["body"].empty())
                step.references["body"] = name->feature;
            if (name->feature != step.references["body"])
                return refuse(step, Error::bad_input, "Its edges are on more than one body.");
            step.picks.push_back({kernel::Part::edge, name->path,
                                  name->seen ? std::optional<naming::Fingerprint>(*name->seen) : std::nullopt, naming::Takes::several});
            letters += *letter;
        }
    }
    if (step.picks.empty())
        return refuse(step, Error::bad_input, "No edge is chosen.");
    for (const auto &letter : order) {
        const auto root = root_of(same, letter);
        if (root.empty())
            return refuse(step, Error::bad_input, "Group " + letter + " and " + same[letter] + " take their sizes from each other.");
        if (!same.contains(root))
            return refuse(step, Error::bad_input, "Group " + letter + " takes its sizes from group " + root + ", which is not there.");
        for (const auto *prefix : {"size", "size2"})
            if (const auto found = step.values.find(prefix + root); found != step.values.end())
                step.values[prefix + letter] = found->second;
        if (const auto angle = number_of(params, "angle" + root))
            step.values["angle" + letter] = *angle;
        if (!step.values.contains("size" + letter) && !step.problem)
            return refuse(step, Error::bad_input, "Group " + letter + " has no size.");
    }
    step.references["groups"] = letters;
    if (!yes(params.contains("chain") ? &params.at("chain") : nullptr, true))
        step.references["chain"] = "no";
    if (const auto *corners = model_steps::text_of(params, "corners"); corners && *corners == "smooth")
        step.references["corners"] = "smooth";
    if (feature.type == "chamfer") {
        const auto *type = model_steps::text_of(params, "type");
        step.references["type"] = type ? *type : "equal";
        if (!flips.empty())
            step.references["flip"] = flips;
    }
}

} // namespace eval::model_rounds
