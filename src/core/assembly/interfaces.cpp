#include "core/assembly/interfaces.h"

#include "core/assembly/instances.h"
#include "core/assembly/mates.h"
#include "core/attach/attachment.h"
#include "core/kernel/motion.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Feature;
using core::Model;

const std::string *text(const json::Object &params, std::string_view name) {
    const auto found = params.find(std::string(name));
    return found == params.end() ? nullptr : found->second.as<std::string>();
}

bool is(const json::Object &params, std::string_view name, std::string_view wanted) {
    const auto *value = text(params, name);
    return value && *value == wanted;
}

using Is = std::function<bool(const Feature &)>;

std::shared_ptr<const Feature> first(const Model &model, const Is &wanted) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (wanted(*feature))
                return feature;
    return nullptr;
}

/** Takes the steps out of their parts; the bar of a part stays before the same step. */
void erase(Model &model, const Is &unwanted) {
    for (auto &held : model.parts) {
        if (std::ranges::none_of(held->features, [&](const auto &one) { return unwanted(*one); }))
            continue;
        auto part = std::make_shared<core::Part>(*held);
        for (std::size_t i = part->features.size(); i-- > 0;)
            if (unwanted(*part->features[i])) {
                part->features.erase(part->features.begin() + static_cast<std::ptrdiff_t>(i));
                if (part->marker && *part->marker > i)
                    --*part->marker;
            }
        held = std::move(part);
    }
}

bool has_any(const Model &model) {
    return first(model, [](const Feature &one) { return one.type == "interface" || !joint_of_sketch(one).empty(); }) != nullptr;
}

std::set<std::string> ids_of(const Model &model) {
    std::set<std::string> all;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            all.insert(feature->id);
    return all;
}

/** Gives the sketch and the steps of each joint its new name, where they had the old one. */
void rename(const Model &before, Model &after) {
    std::map<std::string, std::string> names; // from the old one of a sketch or step to the new one, by joint and old name
    for (const auto &mate : after.mates)
        if (const auto was = find_mate(before, mate->id)) {
            const auto then = pair_words(before, *was), now = pair_words(after, *mate);
            if (then != now) {
                names.emplace(mate->id + "/" + interface_sketch_name(then), interface_sketch_name(now));
                names.emplace(mate->id + "/" + interface_step_name(then), interface_step_name(now));
            }
        }
    if (names.empty())
        return;
    for (auto &held : after.parts) {
        std::shared_ptr<core::Part> part;
        for (std::size_t i = 0; i < held->features.size(); ++i) {
            const auto &one = *held->features[i];
            const auto *joint = one.type == "interface" ? text(one.params, "joint") : nullptr;
            const auto found = names.find((joint ? *joint : joint_of_sketch(one)) + "/" + one.name);
            if (found == names.end())
                continue;
            if (!part)
                part = std::make_shared<core::Part>(*held);
            auto renamed = std::make_shared<Feature>(one);
            renamed->name = found->second;
            part->features[i] = std::move(renamed);
        }
        if (part)
            held = std::move(part);
    }
}

} // namespace

std::variant<Meeting, std::string> meeting_of(const Model &model, const Mate &mate) {
    if (mate.still.on != "face" || mate.moving.on != "face" || mate.still.sort != Sort::plane || mate.moving.sort != Sort::plane)
        return "It needs a joint between two flat faces that touch.";
    const auto still = reached(model, mate.parent, mate.still.place), moving = reached(model, mate.parent, mate.moving.place);
    if (!still || !moving)
        return "A part of the joint is no longer there.";
    const auto &offset = mate.offset;
    if (std::abs(std::abs(offset[8]) - 1) > 1e-6 || std::abs(offset[11]) > 0.01)
        return "The two faces of the joint " + pair_words(model, mate) + " do not touch.";
    // The still frame may look into the part: the joint can be turned round. The moving one never is, and it looks against the still part.
    const double out = offset[8] < 0 ? 1 : -1;
    const auto &f = mate.still.frame;
    Meeting met{.still = {{f[9], f[10], f[11]}, {f[0], f[3], f[6]}, {out * f[2], out * f[5], out * f[8]}},
                .moving = {},
                .still_part = still->instance->source,
                .moving_part = moving->instance->source,
                .still_body = mate.still.name.feature,
                .moving_body = mate.moving.name.feature};
    const auto over = kernel::then(kernel::then(back(motion_of(f)), back(motion_of(offset))), motion_of(mate.moving.frame));
    met.moving = {kernel::applied(over, met.still.origin), kernel::turned_by(over, met.still.x_axis), kernel::turned_by(over, met.still.normal)};
    return met;
}

kernel::Plane at_middle(kernel::Plane plane, const json::Value &attachment) {
    const auto *middle = attachment.member("middle");
    const auto *list = middle ? middle->as<json::Array>() : nullptr;
    if (!list || list->size() != 2 || !(*list)[0].as<double>() || !(*list)[1].as<double>())
        return plane;
    const double u = *(*list)[0].as<double>(), v = *(*list)[1].as<double>();
    const auto &x = plane.x_axis, &n = plane.normal;
    const kernel::Vec3 y{n.y * x.z - n.z * x.y, n.z * x.x - n.x * x.z, n.x * x.y - n.y * x.x};
    plane.origin = {plane.origin.x + u * x.x + v * y.x, plane.origin.y + u * x.y + v * y.y, plane.origin.z + u * x.z + v * y.z};
    return plane;
}

std::variant<kernel::FlatFace, std::string> on_joint(const Model &model, const json::Value &attachment) {
    const auto *id = attachment.member("joint") ? attachment.member("joint")->as<std::string>() : nullptr;
    const auto mate = id ? find_mate(model, *id) : nullptr;
    if (!mate)
        return "The joint is no longer there.";
    const auto met = meeting_of(model, *mate);
    if (const auto *why = std::get_if<std::string>(&met))
        return *why;
    return kernel::FlatFace{at_middle(std::get<Meeting>(met).still, attachment), 0, 0};
}

std::string joint_of_sketch(const Feature &feature) {
    const auto attachment = feature.params.find("attachment");
    if (feature.type != "sketch" || attachment == feature.params.end())
        return {};
    const auto *joint = attachment->second.member("joint");
    return joint && joint->as<std::string>() ? *joint->as<std::string>() : std::string();
}

std::shared_ptr<const Feature> sketch_of_joint(const Model &model, std::string_view mate) {
    return first(model, [&](const Feature &one) { return !mate.empty() && joint_of_sketch(one) == mate; });
}

std::shared_ptr<const Feature> main_step(const Model &model, const Feature &step) {
    if (step.type != "interface")
        return nullptr;
    const auto *main = text(step.params, "main");
    return core::attach::feature_of(model, main ? *main : step.id);
}

std::shared_ptr<const Feature> main_of_sketch(const Model &model, std::string_view sketch) {
    return first(model, [&](const Feature &one) { return one.type == "interface" && is(one.params, "sketch", sketch); });
}

std::vector<std::shared_ptr<const Feature>> other_steps(const Model &model, std::string_view main) {
    std::vector<std::shared_ptr<const Feature>> all;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->type == "interface" && is(feature->params, "main", main))
                all.push_back(feature);
    return all;
}

std::shared_ptr<const Feature> cutting_step(const Model &model, const Feature &main) {
    if (is(main.params, "adds", "moving"))
        return core::attach::feature_of(model, main.id);
    const auto others = other_steps(model, main.id);
    return others.empty() ? nullptr : others.front();
}

std::string interface_sketch_name(const std::string &joint) { return joint + " sketch"; }
std::string interface_step_name(const std::string &joint) { return joint + " interface"; }

void settle_interfaces(const Model &before, Model &after) {
    if ((before.parts == after.parts && before.mates == after.mates && before.instances == after.instances) || !has_any(after))
        return;
    const auto was = ids_of(before);
    // What a joint had goes with it.
    erase(after, [&](const Feature &one) {
        const auto *joint = one.type == "interface" ? text(one.params, "joint") : nullptr;
        const auto id = joint ? *joint : joint_of_sketch(one);
        return !id.empty() && !find_mate(after, id) && find_mate(before, id);
    });
    const auto gone = [&](const std::string *id, const std::set<std::string> &now) { return id && was.contains(*id) && !now.contains(*id); };
    auto now = ids_of(after);
    erase(after, [&](const Feature &one) {
        return one.type == "interface" && (gone(text(one.params, "sketch"), now) ||
                                           (text(one.params, "sketch") && !other_steps(before, one.id).empty() && other_steps(after, one.id).empty()));
    });
    now = ids_of(after);
    erase(after, [&](const Feature &one) { return one.type == "interface" && gone(text(one.params, "main"), now); });
    rename(before, after);
}

} // namespace assembly
