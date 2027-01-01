#include "core/assembly/interface_commands.h"

#include "core/assembly/instances.h"
#include "core/assembly/interfaces.h"
#include "core/assembly/mate_frames.h"
#include "core/assembly/mates.h"
#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/command_support.h"
#include "core/eval/plan.h"
#include "core/kernel/motion.h"
#include "core/kernel/splits.h"
#include "core/params/commands.h"
#include "core/project_commands.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using namespace core::command_support;
using core::Applied;
using core::Feature;
using core::Model;
using core::Refusal;
using kernel::Vec3;

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

/** The flat face of a body that lies in a plane and looks along its normal or against it; nothing when it has none with a name. */
std::optional<End> face_in(const core::attach::Body &body, const std::string &id, const kernel::Plane &plane, double way) {
    const Vec3 n{way * plane.normal.x, way * plane.normal.y, way * plane.normal.z};
    for (std::uint32_t face = 1; face <= static_cast<std::uint32_t>(kernel::face_count(body.shape())); ++face) {
        const auto found = found_on(body, kernel::Part::face, face);
        if (!found || found->sort != Sort::plane)
            continue;
        const auto &f = found->frame;
        const Vec3 away{f[9] - plane.origin.x, f[10] - plane.origin.y, f[11] - plane.origin.z};
        if (dot({f[2], f[5], f[8]}, n) < 0.99999 || std::abs(dot(away, n)) > 0.01)
            continue;
        if (auto name = body.name_of(kernel::Part::face, face, id)) {
            End end;
            end.on = "face";
            end.name = std::move(*name);
            end.sort = Sort::plane;
            end.frame = f;
            return end;
        }
    }
    return std::nullopt;
}

/** Whether the face of an end, as it is now, looks along a direction. */
bool looks_along(const core::attach::Bodies &bodies, const End &end, const Vec3 &way) {
    const auto body = bodies(end.name.feature);
    const auto outcome = body ? body->find(kernel::Part::face, end.name, naming::Takes::plane) : naming::Outcome{};
    if (outcome.state != naming::Outcome::State::found)
        return false;
    const auto found = found_on(*body, kernel::Part::face, outcome.numbers.front());
    return found && dot({found->frame[2], found->frame[5], found->frame[8]}, way) > 0.99;
}

/** Whether the two faces of a joint lie against each other. */
bool against(const Model &model, const core::attach::Bodies &bodies, const Mate &mate) {
    const auto met = meeting_of(model, mate);
    const auto *meeting = std::get_if<Meeting>(&met);
    if (!meeting)
        return false;
    const auto &n = meeting->moving.normal;
    return looks_along(bodies, mate.still, meeting->still.normal) && looks_along(bodies, mate.moving, {-n.x, -n.y, -n.z});
}

/**
 * The fixed joint held by the two faces that touch, instead of by what was picked for it: whole parts, edges or other faces. Nothing
 * moves. Nothing when the parts touch with no flat faces.
 */
std::optional<Mate> by_faces(const Model &model, const core::attach::Bodies &bodies, const Mate &mate) {
    const auto still = reached(model, mate.parent, mate.still.place), moving = reached(model, mate.parent, mate.moving.place);
    if (!still || !moving)
        return std::nullopt;
    // From the axes of the moving part to those of the still one.
    const auto over = kernel::then(kernel::then(back(motion_of(mate.moving.frame)), motion_of(mate.offset)), motion_of(mate.still.frame));
    const auto plan = eval::plan_of(model);
    for (const auto *one : bodies_of(plan, still->instance->source))
        for (const auto *other : bodies_of(plan, moving->instance->source)) {
            const auto a = bodies(one->id), b = bodies(other->id);
            const auto beside = a && b ? kernel::placed(b->shape(), over) : kernel::Result<kernel::Made>(kernel::Failure{kernel::Error::bad_input, {}});
            const auto seam = beside ? kernel::seam_of(a->shape(), beside->shape) : kernel::Result<kernel::Plane>(beside.failure());
            if (!seam)
                continue;
            const auto home = back(over);
            const kernel::Plane there{kernel::applied(home, seam->origin), kernel::turned_by(home, seam->x_axis), kernel::turned_by(home, seam->normal)};
            auto first = face_in(*a, one->id, *seam, 1), second = face_in(*b, other->id, there, -1);
            if (!first || !second)
                continue;
            Mate held = mate;
            first->place = mate.still.place;
            second->place = mate.moving.place;
            held.offset = at_of(kernel::then(kernel::then(motion_of(second->frame), over), back(motion_of(first->frame))));
            held.still = std::move(*first);
            held.moving = std::move(*second);
            held.automatic = false;
            return held;
        }
    return std::nullopt;
}

/** The middle of the face of the still part, along the axes of the plane where the parts meet. */
json::Value middle_of(const core::attach::Bodies &bodies, const End &still, const kernel::Plane &plane) {
    const auto body = bodies(still.name.feature);
    const auto outcome = body ? body->find(kernel::Part::face, still.name, naming::Takes::plane) : naming::Outcome{};
    const auto face = outcome.numbers.empty() ? kernel::Result<kernel::FlatFace>(kernel::Failure{kernel::Error::bad_input, {}})
                                              : kernel::flat_face(body->shape(), outcome.numbers);
    if (!face)
        return json::Value{json::Array{{0.0}, {0.0}}};
    const auto &x = plane.x_axis, &n = plane.normal, &at = face->plane.origin;
    const Vec3 y{n.y * x.z - n.z * x.y, n.z * x.x - n.x * x.z, n.x * x.y - n.y * x.x};
    const Vec3 away{at.x - plane.origin.x, at.y - plane.origin.y, at.z - plane.origin.z};
    const auto rounded = [](double value) { return std::round(value * 1e6) / 1e6 + 0.0; };
    return json::Value{json::Array{{rounded(dot(away, x))}, {rounded(dot(away, y))}}};
}

Outcome add_interface_sketch(const Model &before, const json::Value &args) {
    const auto &id = text(args, "mate");
    const auto was = find_mate(before, id);
    if (!was)
        return core::project_commands::unknown("mate", id);
    if (sketch_of_joint(before, id))
        return Refusal{"The joint " + pair_words(before, *was) + " already has an interface sketch."};
    Applied result{before, {}};
    const auto bodies = core::attach::bodies_of(before);
    auto mate = *was;
    if (!against(before, bodies, mate)) {
        auto held = mate.type == solver::Type::fastened ? by_faces(before, bodies, mate) : std::nullopt;
        if (!held || !against(before, bodies, *held))
            return Refusal{"An interface sketch needs a joint between two flat faces that lie against each other."};
        mate = std::move(*held);
        for (auto &one : result.model.mates)
            if (one->id == id)
                one = std::make_shared<const Mate>(mate);
    }
    const auto meeting = std::get<Meeting>(meeting_of(result.model, mate));
    if (meeting.still_part == meeting.moving_part)
        return Refusal{"Both parts of this joint are copies of the same part, and a shape added to one would be added to the other too. Make one of them a part of its own first."};
    result.name = args.member("name") ? text(args, "name") : interface_sketch_name(pair_words(before, *was));
    Feature feature{"sketch-" + next_number(result.model, "sketch"), "sketch", result.name, sketch::to_json(sketch::Sketch{})};
    feature.params.insert_or_assign("attachment", json::Value{json::Object{{"joint", {id}}, {"middle", middle_of(bodies, mate.still, meeting.still)}}});
    for (std::size_t i = 0; i < result.model.parts.size(); ++i)
        if (result.model.parts[i]->id == meeting.still_part) {
            append(result, i, std::move(feature));
            break;
        }
    return result;
}

/** Takes the settings that are given over into the main step; why not when one of them is no length. */
std::optional<Refusal> take_settings(Model &model, const std::string &part, Feature &main, const json::Value &args) {
    for (const char *name : {"adds", "depth", "fit", "gap"})
        if (const auto *value = args.member(name)) {
            if (std::string_view(name) == "fit" || value->as<std::monostate>()) { // a fit that is chosen counts instead of a typed gap
                main.params.erase("gap");
                main.formulas.erase("gap");
            }
            if (!value->as<std::monostate>())
                main.params.insert_or_assign(name, *value);
        }
    return core::params::take_formulas(model, part, main, args, {"depth", "gap"});
}

/** Whether there is anything in the sketch to make a shape of. */
bool has_shape(const Feature &drawing) {
    const auto read = sketch::from_json(drawing.params);
    const auto *drawn = std::get_if<sketch::Sketch>(&read);
    return drawn && !sketch::regions(*drawn).list.empty();
}

Outcome add_interface(const Model &before, const json::Value &args) {
    const auto &id = text(args, "sketch");
    const auto drawing = core::attach::feature_of(before, id);
    if (!drawing)
        return core::project_commands::unknown("sketch", id);
    const auto joint = joint_of_sketch(*drawing);
    const auto mate = joint.empty() ? nullptr : find_mate(before, joint);
    if (!mate)
        return Refusal{drawing->name + " is not the interface sketch of a joint."};
    if (main_of_sketch(before, id))
        return Refusal{"The interface of " + pair_words(before, *mate) + " is already there. Change it with edit_interface."};
    if (!has_shape(*drawing))
        return Refusal{"Draw the shape of the join."};
    const auto met = meeting_of(before, *mate);
    if (const auto *why = std::get_if<std::string>(&met))
        return Refusal{*why};
    const auto &meeting = std::get<Meeting>(met);
    Applied result{before, interface_step_name(pair_words(before, *mate))};
    const auto number = std::stoul(next_number(result.model, "interface"));
    Feature main{"interface-" + std::to_string(number), "interface", result.name,
                 json::Object{{"joint", {joint}}, {"sketch", {id}}, {"side", {std::string("still")}}, {"body", {meeting.still_body}}, {"fit", {std::string("slip")}}}};
    if (auto refused = take_settings(result.model, meeting.still_part, main, args))
        return std::move(*refused);
    Feature other{"interface-" + std::to_string(number + 1), "interface", result.name,
                  json::Object{{"joint", {joint}}, {"main", {main.id}}, {"side", {std::string("moving")}}, {"body", {meeting.moving_body}}}};
    for (std::size_t i = 0; i < result.model.parts.size(); ++i) {
        const auto part = result.model.parts[i]->id;
        if (part == meeting.still_part)
            append(result, i, main);
        else if (part == meeting.moving_part)
            append(result, i, other);
    }
    return result;
}

Outcome edit_interface(const Model &before, const json::Value &args) {
    const auto &id = text(args, "feature");
    if (auto wrong = not_of_type(before, id, "interface", "an interface"))
        return std::move(*wrong);
    const auto step = core::attach::feature_of(before, id);
    if (!step)
        return core::project_commands::unknown("feature", id);
    const auto main = main_step(before, *step);
    if (!main)
        return Refusal{"The step in the other part that it belongs to is gone."};
    std::optional<Refusal> refusal;
    auto outcome = with_feature(before, main->id, [&](Applied &result, auto &features, std::size_t i) {
        Feature feature = *features[i];
        refusal = take_settings(result.model, part_id_of(before, main->id), feature, args);
        features[i] = std::make_shared<const Feature>(std::move(feature));
    });
    return refusal ? Outcome{*refusal} : outcome;
}

} // namespace

std::vector<core::Command> interface_commands() {
    return {{"add_interface_sketch", &add_interface_sketch, &core::always_needs_bodies}, {"add_interface", &add_interface}, {"edit_interface", &edit_interface}};
}

} // namespace assembly
