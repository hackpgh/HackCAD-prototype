#include "core/eval/model_library.h"

#include "core/attach/attachment.h"
#include "core/eval/key.h"
#include "core/eval/model_steps.h"
#include "core/features/fits.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"
#include "core/library/build.h"
#include "core/params/expression.h"
#include "core/params/names.h"
#include "core/params/parameters.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval::model_library {
namespace {

using kernel::Error;
using kernel::Failure;
using kernel::Vec3;
using model_steps::dot;
using model_steps::minus;
using model_steps::plus;
using model_steps::reference;
using model_steps::times;
using model_steps::value;

constexpr std::string_view SETTING = "set.";

Vec3 cross_of(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

/** The place that people gave the part: a turn and a shift. */
kernel::Motion motion_of(const Step &step) {
    kernel::Motion at;
    for (std::size_t i = 0; i < at.turn.size(); ++i)
        at.turn[i] = value(step, "at" + std::to_string(i), at.turn[i]);
    at.shift = {value(step, "at9"), value(step, "at10"), value(step, "at11")};
    return at;
}

/** The turn by rows `first` after `second`: second, then first. */
std::array<double, 9> product(const std::array<double, 9> &first, const std::array<double, 9> &second) {
    std::array<double, 9> result{};
    for (std::size_t r = 0; r < 3; ++r)
        for (std::size_t c = 0; c < 3; ++c)
            for (std::size_t k = 0; k < 3; ++k)
                result[3 * r + c] += first[3 * r + k] * second[3 * k + c];
    return result;
}

/** The shortest turn that takes the direction `from` to `to`, both of length 1. */
std::array<double, 9> turn_onto(const Vec3 &from, const Vec3 &to) {
    const double c = dot(from, to);
    if (c > 1 - 1e-12)
        return {1, 0, 0, 0, 1, 0, 0, 0, 1};
    if (c < -1 + 1e-12) { // half a turn about any line at right angles
        const auto side = std::abs(from.x) < 0.9 ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
        auto axis = cross_of(from, side);
        axis = times(axis, 1 / std::sqrt(dot(axis, axis)));
        return kernel::turned({{0, 0, 0}, axis}, 180).turn;
    }
    const auto v = cross_of(from, to);
    const double k = 1 / (1 + c);
    return {c + v.x * v.x * k,       v.x * v.y * k - v.z, v.x * v.z * k + v.y, v.y * v.x * k + v.z, c + v.y * v.y * k,
            v.y * v.z * k - v.x,     v.z * v.x * k - v.y, v.z * v.y * k + v.x, c + v.z * v.z * k};
}

/** What a face of the host looks like, by its name. */
kernel::Result<kernel::Looks> looks_of(const Solid &host, const std::string &path, naming::Takes takes) {
    const auto numbers = model_steps::face_of(host, path, takes);
    if (!numbers)
        return numbers.failure();
    const auto seen = kernel::looks(host.shape, kernel::Part::face, {numbers->front()});
    if (!seen)
        return seen.failure();
    return seen->front();
}

/** The connector that a joint names; the first seat, or the first, when it names none; null when the part has none. */
const library::Connector *connector_of(const library::Part &part, const std::string &name) {
    const library::Connector *found = nullptr;
    for (const auto &one : part.connectors)
        if (name.empty() ? one.kind == "seat" : one.name == name)
            return &one;
        else if (!found && name.empty())
            found = &one;
    return found;
}

/** The settings as the step has them worked out. */
library::Settings settings_of(const Step &step) {
    library::Settings settings;
    for (const auto &[name, text] : step.references)
        if (name.starts_with(SETTING))
            settings.emplace(name.substr(SETTING.size()), text);
    return settings;
}

/**
 * Where the part goes (R-LIB-005 C6, C7): as people placed it, moved by `move`; when it is joined, its seat on the face with its
 * up along the face's outward normal, and its connector where the hole's axis meets the face, or straight below where people put it.
 */
kernel::Result<kernel::Motion> placement(const Inputs &inputs, const library::Part &part) {
    const auto &step = inputs.step;
    auto at = motion_of(step);
    const Vec3 move{value(step, "move0"), value(step, "move1"), value(step, "move2")};
    const auto body = reference(step, "jointBody");
    if (body.empty()) {
        at.shift = plus(at.shift, move);
        return at;
    }
    const auto *host = model_steps::solid_of(inputs, body, reference(step, "jointAfter"));
    if (!host)
        return Failure{Error::lost_reference, "The body that it sits on is not built before it."};
    const auto face = looks_of(*host, reference(step, "jointFace"), naming::Takes::plane);
    if (!face)
        return face.failure();
    if (face->form != kernel::Form::flat || !face->direction)
        return Failure{Error::lost_reference, "The face that it sits on is not flat any longer."};
    const auto normal = *face->direction;
    at.turn = onto_face(at.turn, normal);
    const auto *connector = connector_of(part, reference(step, "connector"));
    Vec3 local = connector ? Vec3{connector->at[0], connector->at[1], connector->at[2]} : Vec3{};
    if (const auto cut = static_cast<std::size_t>(value(step, "jointCut")); cut > 0) {
        const auto cuts = library::cuts_of(part, reference(step, "size"), settings_of(step), {});
        const auto *pieces = std::get_if<std::vector<library::PlacedCut>>(&cuts);
        if (!pieces || cut > pieces->size())
            return Failure{Error::lost_reference, "The part has no piece " + std::to_string(cut) + " in its footprint any longer."};
        local = (*pieces)[cut - 1].at;
    }
    auto point = kernel::applied(at, local);
    if (const auto hole_path = reference(step, "jointHole"); !hole_path.empty()) {
        const auto hole = looks_of(*host, hole_path, naming::Takes::one);
        if (!hole)
            return hole.failure();
        if (!hole->direction || std::abs(dot(*hole->direction, normal)) < 1e-6)
            return Failure{Error::lost_reference, "The hole that it sits in does not cross its face any longer."};
        point = plus(hole->centre, times(*hole->direction, dot(minus(face->centre, hole->centre), normal) / dot(*hole->direction, normal)));
    } else {
        point = minus(point, times(normal, dot(minus(point, face->centre), normal)));
    }
    at.shift = plus(minus(point, kernel::turned_by({at.turn, {}}, local)), move);
    return at;
}

/** The part that the step's kept file holds. */
kernel::Result<library::Part> part_of(const Step &step) {
    if (!step.data)
        return Failure{Error::bad_input, "The project does not keep the file of " + reference(step, "part") + "."};
    auto read = library::read_part(*step.data, library::Origin::project);
    if (auto *refusal = std::get_if<core::Refusal>(&read))
        return Failure{Error::bad_input, "The kept file of " + reference(step, "part") + " cannot be read: " + refusal->reason};
    return std::get<library::Part>(std::move(read));
}

/** A setting's formula worked out in the project, as a formula the part takes; a plain number typed in inches is a length. */
std::optional<std::string> setting_value(const core::params::Names &names, std::string_view scope, const json::Value &formula,
                                         std::string &problem) {
    const auto typed = core::params::formula_text(formula);
    const auto *in = formula.member("typed");
    const auto units = in && in->as<std::string>() && *in->as<std::string>() == "in" ? core::Units::inch_fractions : core::Units::mm;
    const auto result = core::params::evaluate(typed, units, [&](std::string_view name) { return names.value(name, scope); });
    if (const auto *wrong = std::get_if<core::params::Problem>(&result)) {
        problem = wrong->reason;
        return std::nullopt;
    }
    auto quantity = std::get<core::params::Quantity>(result);
    if (quantity.kind == core::params::Kind::number && quantity.unit != 1)
        quantity = {.kind = core::params::Kind::length, .value = quantity.value * quantity.unit, .unit = 1};
    return core::params::as_formula(quantity);
}

/** What a library part's step and that of its footprint both take from the part's feature. */
void take_part(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan) {
    const auto &params = feature.params;
    for (const char *name : {"part", "size", "as"})
        if (const auto *text = model_steps::text_of(params, name))
            step.references[name] = *text;
    for (const auto &[name, list] : {std::pair{"at", 12}, std::pair{"move", 3}}) {
        const auto found = params.find(name);
        const auto numbers = model_steps::numbers_of(found == params.end() ? nullptr : &found->second, list);
        for (std::size_t i = 0; i < numbers.size(); ++i)
            step.values[name + std::to_string(i)] = numbers[i];
    }
    if (const auto found = params.find("joint"); found != params.end()) {
        const auto &joint = found->second;
        for (const auto &[from, into] : {std::pair{"body", "jointBody"}, std::pair{"face", "jointFace"}, std::pair{"hole", "jointHole"},
                                         std::pair{"connector", "connector"}})
            if (const auto *text = joint.member(from) ? joint.member(from)->as<std::string>() : nullptr)
                step.references[into] = *text;
        if (const auto *cut = joint.member("cut"); cut && cut->as<double>())
            step.values["jointCut"] = *cut->as<double>();
        const auto after = model_steps::last_before(plan, model, reference(step, "jointBody"), feature);
        if (after.empty())
            model_steps::refuse(step, Error::lost_reference, "The body that it sits on is not before it in this part.");
        else
            step.after.push_back(after);
        step.references["jointAfter"] = after;
    }
    const auto kept = model.library.find(reference(step, "part"));
    if (kept == model.library.end() || !kept->second)
        return model_steps::refuse(step, Error::bad_input, "The project does not keep the file of " + reference(step, "part") + ".");
    step.data = kept->second;
    step.references["data"] = text_of(sha256(*kept->second));
    std::optional<core::params::Names> names;
    const auto *in = core::attach::part_of(model, feature.id);
    for (const auto &[field, formula] : feature.formulas) {
        if (!field.starts_with(SETTING))
            continue;
        if (!names)
            names.emplace(model);
        std::string problem;
        if (const auto text = setting_value(*names, in ? in->id : std::string(), formula, problem))
            step.references[field] = *text;
        else
            model_steps::refuse(step, Error::bad_input, "The setting " + field.substr(SETTING.size()) + ": " + problem);
    }
}

/** Whether the host has a round hole along a piece's axis, as large or larger (R-LIB-006 C2). */
bool has_hole(const std::vector<kernel::Bore> &bores, const Vec3 &at, const Vec3 &axis, double diameter) {
    for (const auto &bore : bores) {
        const auto across = cross_of(bore.direction, axis);
        const auto off = minus(at, bore.start);
        const auto aside = minus(off, times(bore.direction, dot(off, bore.direction)));
        if (dot(across, across) < 1e-10 && dot(aside, aside) < 1e-4 && bore.diameter >= diameter - 1e-3)
            return true;
    }
    return false;
}

} // namespace

std::array<double, 9> onto_face(const std::array<double, 9> &turn, const Vec3 &normal) {
    return product(turn_onto(kernel::turned_by({turn, {}}, {0, 0, 1}), normal), turn);
}

kernel::Result<Solid> library_part(const Inputs &inputs) {
    const auto part = part_of(inputs.step);
    if (!part)
        return part.failure();
    const auto built = library::build(*part, reference(inputs.step, "size"), settings_of(inputs.step));
    if (const auto *refusal = std::get_if<core::Refusal>(&built))
        return Failure{Error::bad_input, refusal->reason};
    const auto at = placement(inputs, *part);
    if (!at)
        return at.failure();
    auto made = kernel::placed(std::get<kernel::Shape>(built), *at);
    if (!made)
        return made.failure();
    Solid solid{made->shape, {}};
    solid.placed = std::make_shared<const kernel::Motion>(*at);
    // By the numbers of the faces of the part as it is built, which are the same each time it is.
    for (const auto &from : made->faces)
        solid.faces.push_back(from.empty() ? std::vector<std::string>{}
                                           : std::vector{inputs.step.id + "/face-" + std::to_string(from.front().number)});
    return solid;
}

void read_library_part(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view /*part*/) {
    take_part(step, feature, model, plan);
    if (const auto found = feature.params.find("bought"); found != feature.params.end() && found->second.as<bool>() && *found->second.as<bool>())
        step.references["bought"] = "yes";
}

void place_library_part(Plan &plan, Step step, std::string_view part) {
    auto name = step.name;
    own_body(plan, std::move(step), part);
    plan.bodies.back().name = std::move(name);
}

kernel::Result<Solid> footprint(const Inputs &inputs) {
    const auto &step = inputs.step;
    if (!inputs.body)
        return Failure{Error::lost_reference, "There is no body to cut the footprint into."};
    const auto part = part_of(step);
    if (!part)
        return part.failure();
    library::Gaps gaps;
    for (const auto &[name, gap] : step.values)
        if (name.starts_with("gap."))
            gaps.emplace(name.substr(4), gap);
    const auto cuts = library::cuts_of(*part, reference(step, "size"), settings_of(step), gaps);
    if (const auto *refusal = std::get_if<core::Refusal>(&cuts))
        return Failure{Error::bad_input, refusal->reason};
    const auto at = placement(inputs, *part);
    if (!at)
        return at.failure();
    const auto bores = kernel::bores(inputs.body->shape);
    if (!bores)
        return bores.failure();
    const auto axis = kernel::turned_by(*at, {0, 0, -1});
    Solid solid = *inputs.body;
    std::size_t missed = 0, n = 0;
    for (const auto &cut : std::get<std::vector<library::PlacedCut>>(cuts)) {
        ++n;
        if (has_hole(*bores, kernel::applied(*at, cut.at), axis, cut.diameter))
            continue;
        const auto placed = kernel::placed(cut.shape, *at);
        if (!placed)
            return placed.failure();
        features::Named tool{placed->shape, {}};
        for (const auto &from : placed->faces)
            tool.faces.push_back(from.empty() ? std::vector<std::string>{}
                                              : std::vector{step.id + "/cut-" + std::to_string(n) + "/face-" +
                                                            std::to_string(from.front().number)});
        const auto apart = kernel::gap(solid.shape, placed->shape);
        if (!apart)
            return apart.failure();
        auto cut_into = *apart > 1e-6 ? kernel::Result<Solid>{Failure{Error::touches_nothing, {}}} : model_steps::cut_by(solid, tool);
        if (!cut_into && cut_into.failure().error != Error::touches_nothing)
            return cut_into.failure();
        const auto before = kernel::measure(solid.shape), after = cut_into ? kernel::measure(cut_into->shape) : before;
        if (!cut_into || (before && after && std::abs(before->volume - after->volume) <= 1e-6 * std::max(1.0, before->volume))) {
            ++missed; // R-LIB-006 C7: reported, and the part stays
            continue;
        }
        solid = std::move(*cut_into);
    }
    if (missed > 0)
        solid.check = missed == 1 ? std::string("1 hole misses the part.") : std::to_string(missed) + " holes miss the part.";
    return solid;
}

void read_footprint(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto *of = model_steps::text_of(feature.params, "of");
    const auto owner = of ? core::attach::feature_of(model, *of) : nullptr;
    if (!owner || owner->type != "library_part")
        return model_steps::refuse(step, Error::lost_reference, "The part whose footprint it is is not there any longer.");
    take_part(step, *owner, model, plan);
    step.references["of"] = owner->id;
    if (const auto *body = model_steps::text_of(feature.params, "body"))
        step.references["body"] = *body;
    else
        step.references["body"] = reference(step, "jointBody");
    const core::Part *in = nullptr;
    for (const auto &one : model.parts)
        if (one->id == part)
            in = one.get();
    for (const auto fit : {features::Fit::clearance, features::Fit::running, features::Fit::slip, features::Fit::press})
        step.values["gap." + std::string(features::name(fit))] = features::gap_of(model, in, fit).value;
}

} // namespace eval::model_library
