#include "core/attach/sketch_faces.h"

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/command_support.h"
#include "core/eval/plan.h"
#include "core/sketch/args.h"

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace core::attach {
namespace {

/** What a sketch lies on: the name of a flat face and what it looked like before the sketch. */
struct Base {
    PartName name;
    kernel::Looks looks;
};

/** The flat face that a sketch lies on; nothing when it lies on none, or lost it. */
std::optional<Base> base_of(const Model &model, const Feature &sketch) {
    const auto attachment = sketch.params.find("attachment");
    if (attachment == sketch.params.end() || !attachment->second.member("face") || attachment->second.member("at"))
        return {};
    const auto found = find_face(before_sketch(model, sketch), attachment->second);
    if (!found.problem.empty() || found.outcome.state != naming::Outcome::State::found)
        return {};
    const auto looks = kernel::looks(found.body->shape(), kernel::Part::face, found.outcome.numbers);
    if (!looks)
        return {};
    return Base{*part_name_from(attachment->second.member("face")), looks->front()};
}

} // namespace

std::vector<BodyFaces> faces_of_sketch(const Model &model, const std::string &sketch, const std::string &before) {
    const auto [feature, part] = sketch_args::find_sketch(model, sketch);
    const auto base = feature ? base_of(model, *feature) : std::nullopt;
    if (!base)
        return {};
    const auto until = before.empty() ? nullptr : feature_of(model, before);
    const auto shown = until ? before_sketch(model, *until) : model;
    const auto bodies = bodies_of(shown);
    std::vector<BodyFaces> all;
    for (const auto &planned : eval::plan_of(shown).bodies) {
        const auto body = planned.merged_into.empty() ? bodies(planned.id) : nullptr;
        if (!body)
            continue;
        const auto numbers = body->index.find(kernel::Part::face, base->name.path);
        const auto looks = numbers.empty() ? std::nullopt : std::optional(kernel::looks(body->shape(), kernel::Part::face, numbers));
        if (!looks || !*looks)
            continue;
        BodyFaces found{planned.id, {}};
        for (std::size_t i = 0; i < numbers.size(); ++i)
            if (naming::in_one_plane((**looks)[i], base->looks)) // a step may have moved a face and left it its name
                found.numbers.push_back(numbers[i]);
        if (!found.numbers.empty())
            all.push_back(std::move(found));
    }
    return all;
}

json::Value read_sketch_faces(const Session &session, const json::Value &args) {
    using command_support::text;
    const auto model = session.document().snapshot();
    const auto &sketch = text(args, "sketch");
    if (!sketch_args::find_sketch(*model, sketch).feature)
        return sketch_args::problem("There is no sketch " + sketch + ".");
    const auto *before = args.member("before") ? args.member("before")->as<std::string>() : nullptr;
    if (before && !feature_of(*model, *before))
        return sketch_args::problem("There is no feature " + *before + ".");
    json::Array bodies;
    for (const auto &[body, numbers] : faces_of_sketch(*model, sketch, before ? *before : std::string())) {
        json::Array faces;
        for (const auto number : numbers)
            faces.push_back({static_cast<double>(number)});
        bodies.push_back({json::Object{{"body", {body}}, {"faces", {std::move(faces)}}}});
    }
    return {json::Object{{"bodies", {std::move(bodies)}}}};
}

} // namespace core::attach
