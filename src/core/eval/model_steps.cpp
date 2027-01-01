/**
 * @file
 * The steps of the extrude and of push-pull (R-FEAT-001 to R-FEAT-003).
 */
#include "core/eval/model_steps.h"

#include "core/attach/attachment.h"
#include "core/json.h"
#include "core/kernel/face.h"
#include "core/naming/names.h"
#include "core/naming/reference.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_steps {

using kernel::Error;
using kernel::Failure;

std::string reference(const Step &step, const std::string &name) {
    const auto found = step.references.find(name);
    return found == step.references.end() ? std::string() : found->second;
}

double value(const Step &step, const std::string &name, double otherwise) {
    const auto found = step.values.find(name);
    return found == step.values.end() ? otherwise : found->second;
}

/** The numbers of a list in JSON, as many as wanted; empty when it is not that. */
std::vector<double> numbers_of(const json::Value *value, std::size_t count) {
    const auto *list = value ? value->as<json::Array>() : nullptr;
    if (!list || list->size() != count)
        return {};
    std::vector<double> numbers;
    for (const auto &entry : *list) {
        const auto *number = entry.as<double>();
        if (!number)
            return {};
        numbers.push_back(*number);
    }
    return numbers;
}

kernel::Plane moved_by(const kernel::Plane &plane, double by) {
    auto moved = plane;
    moved.origin = {plane.origin.x + by * plane.normal.x, plane.origin.y + by * plane.normal.y, plane.origin.z + by * plane.normal.z};
    return moved;
}

double dot(const kernel::Vec3 &a, const kernel::Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
kernel::Vec3 times(const kernel::Vec3 &v, double by) { return {v.x * by, v.y * by, v.z * by}; }
kernel::Vec3 plus(const kernel::Vec3 &a, const kernel::Vec3 &b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
kernel::Vec3 minus(const kernel::Vec3 &a, const kernel::Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }

std::optional<kernel::Failure> join_into(std::optional<features::Named> &all, features::Named one) {
    if (!all) {
        all = std::move(one);
        return std::nullopt;
    }
    const auto both = kernel::combine_traced(kernel::Boolean::join, all->shape, one.shape);
    if (!both)
        return both.failure();
    all = features::Named{both->shape, naming::follow(both->faces, {&all->faces, &one.faces})};
    return std::nullopt;
}

std::optional<kernel::Failure> join_pieces(std::optional<features::Named> &all, const std::vector<features::joint::Piece> &pieces, const std::string &step) {
    for (const auto &piece : pieces) {
        auto one = features::joint::solid_of(piece, step);
        if (!one)
            return one.failure();
        if (auto failed = join_into(all, std::move(*one)))
            return failed;
    }
    return std::nullopt;
}

void default_gap(Step &step, const core::Model &model, std::string_view part, features::Fit fit) {
    const core::Part *in = nullptr;
    for (const auto &one : model.parts)
        if (one->id == part)
            in = one.get();
    if (!step.values.contains("gap"))
        step.values["gap"] = features::gap_of(model, in, fit).value;
}

namespace {

/** The extrude of a rectangle with one corner in the origin, as files had it before sketches. */
kernel::Result<Solid> block(const Inputs &inputs) {
    using kernel::Line;
    const auto &values = inputs.step.values;
    const double width = values.at("width"), depth = values.at("depth");
    const kernel::Outline outline{Line{{0, 0}, {width, 0}}, Line{{width, 0}, {width, depth}},
                                  Line{{width, depth}, {0, depth}}, Line{{0, depth}, {0, 0}}};
    auto made = features::evaluate({{outline, {}, {}}}, {values.at("distance")});
    if (!made)
        return made.failure();
    // Its caps are called after the region that was chosen in the sketch, its sides after the pieces of the outline.
    static const std::vector<std::vector<std::string>> pieces{{"line-1", "line-2", "line-3", "line-4"}};
    return Solid{made->shape, features::names(*made, inputs.step.id, naming::region(pieces.front()), pieces)};
}

} // namespace

/**
 * The shape of a body that the step names: the one it works on, or one of those it uses; null when it has none. With
 * `after`, a step of Step::after, the body as that step left it instead, whatever came after it.
 */
const Solid *solid_of(const Inputs &inputs, const std::string &body, const std::string &after) {
    if (!after.empty()) {
        const auto left = inputs.left.find(after);
        return left == inputs.left.end() ? nullptr : left->second;
    }
    if (body == reference(inputs.step, "body"))
        return inputs.body;
    const auto &uses = inputs.step.uses;
    const auto at = std::find(uses.begin(), uses.end(), body);
    if (at == uses.end() || static_cast<std::size_t>(at - uses.begin()) >= inputs.others.size())
        return nullptr;
    return inputs.others[static_cast<std::size_t>(at - uses.begin())];
}

/** The numbers of a face of a body by its name. */
kernel::Result<std::vector<std::uint32_t>> face_of(const Solid &solid, const std::string &path, naming::Takes takes) {
    auto index = naming::Index::of(solid.shape, std::make_shared<const naming::FaceNames>(solid.faces));
    if (!index)
        return index.failure();
    const auto outcome = naming::resolve(*index, {kernel::Part::face, path, {}, takes});
    if (!outcome)
        return outcome.failure();
    if (outcome->state == naming::Outcome::State::lost || outcome->numbers.empty())
        return Failure{Error::lost_reference, "The face " + path + " is not there any longer."};
    return outcome->numbers;
}

/** The plane of the sketch: of the face it lies on, or the one it was given. */
kernel::Result<kernel::Plane> plane_of(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto last = json::parse(reference(step, "plane"));
    std::optional<kernel::Plane> given;
    if (last) {
        const auto origin = core::attach::vector_from(last->member("origin")), x = core::attach::vector_from(last->member("x")),
                   normal = core::attach::vector_from(last->member("normal"));
        if (origin && x && normal)
            given = kernel::Plane{*origin, *x, *normal};
    }
    const auto face = reference(step, "sketchFace");
    if (face.empty()) {
        if (given)
            return *given;
        return Failure{Error::bad_input, "It has no plane."};
    }
    // As the body was when the sketch was drawn, before what came after it changed the face (R-SKT-006 C1).
    const auto *solid = solid_of(inputs, reference(step, "sketchBody"), reference(step, "sketchAfter"));
    const auto at = json::parse(reference(step, "sketchAt")), shift = json::parse(reference(step, "sketchShift"));
    const auto moved = [&shift](const kernel::Plane &plane) { return core::attach::shifted(plane, shift ? &*shift : nullptr); };
    const auto numbers = solid ? face_of(*solid, face, at ? naming::Takes::one : naming::Takes::plane)
                               : kernel::Result<std::vector<std::uint32_t>>(Failure{Error::lost_reference, "There is no body."});
    if (!numbers) {
        if (given) // the face is gone: the sketch stays where it was last (R-SKT-006 C3)
            return *given;
        return Failure{Error::lost_reference, "The face that the sketch lies on is not there any longer."};
    }
    if (at) {
        const auto point = numbers_of(&*at, 3);
        if (point.empty())
            return Failure{Error::bad_input, "`at` must be three numbers."};
        const auto touching = kernel::tangent_plane(solid->shape, numbers->front(), {point[0], point[1], point[2]});
        return touching ? kernel::Result<kernel::Plane>(moved(*touching)) : touching;
    }
    const auto flat = kernel::flat_face(solid->shape, *numbers);
    if (!flat)
        return flat.failure();
    return moved(flat->plane);
}

namespace {

/** How far it goes to end in the face that it is to end in; negative when that is behind the plane. */
kernel::Result<double> to_face(const Inputs &inputs, const kernel::Profile &profile) {
    const auto *solid = solid_of(inputs, reference(inputs.step, "toFaceBody"));
    if (!solid)
        return Failure{Error::lost_reference, "The body of the face where it ends is not there."};
    const auto face = face_of(*solid, reference(inputs.step, "toFace"), naming::Takes::plane);
    if (!face)
        return face.failure();
    return kernel::reach(profile, solid->shape, face->front());
}

features::Direction direction_of(const std::string &text) {
    if (text == "symmetric")
        return features::Direction::symmetric;
    if (text == "two_distances")
        return features::Direction::two_distances;
    return features::Direction::one_side;
}

} // namespace

/** The tool with the body it works on, as the operation says. */
kernel::Result<Solid> combined(const Inputs &inputs, const features::Named &tool) {
    const auto operation = reference(inputs.step, "operation");
    if (operation.empty() || operation == "new_body")
        return Solid{tool.shape, tool.faces};
    if (!inputs.body)
        return Failure{Error::bad_input, "There is no body before it to work on."};
    const auto &body = *inputs.body;
    const auto nothing = [](std::string reason) { return Failure{Error::touches_nothing, std::move(reason)}; };
    kernel::Boolean how = kernel::Boolean::join;
    if (operation == "join") {
        const auto apart = kernel::gap(body.shape, tool.shape);
        if (!apart)
            return apart.failure();
        if (*apart > 1e-6)
            return nothing("It does not touch the body that it is to join.");
    } else if (operation == "cut") {
        how = kernel::Boolean::cut;
    } else if (operation == "intersect") {
        how = kernel::Boolean::intersect;
    } else {
        return Failure{Error::bad_input, "There is no operation " + operation + "."};
    }
    double tolerance = 0;
    const auto made = kernel::combine_traced(how, body.shape, tool.shape, &tolerance);
    if (!made) {
        if (how == kernel::Boolean::intersect && made.failure().error == Error::empty_result)
            return nothing("The shape and the body have nothing in common.");
        return made.failure();
    }
    if (how == kernel::Boolean::cut) {
        const auto before = kernel::measure(body.shape), after = kernel::measure(made->shape);
        if (before && after && std::abs(before->volume - after->volume) <= 1e-6 * std::max(1.0, before->volume))
            return nothing("Nothing to cut here.");
    }
    return Solid{made->shape, naming::follow(made->faces, {&body.faces, &tool.faces}), std::max(tolerance, body.tolerance)};
}

kernel::Result<Solid> cut_by(const Solid &body, const features::Named &tool) {
    double tolerance = 0;
    const auto made = kernel::combine_traced(kernel::Boolean::cut, body.shape, tool.shape, &tolerance);
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&body.faces, &tool.faces}), std::max(tolerance, body.tolerance)};
}

std::vector<features::Region> regions_from(const std::string &text, const kernel::Plane &plane) {
    std::vector<features::Region> regions;
    const auto read = json::parse(text);
    const auto *list = read ? read->as<json::Array>() : nullptr;
    if (!list)
        return regions;
    for (const auto &entry : *list) {
        features::Region region{{{}, {}, plane}, {}, {}};
        if (const auto *name = entry.member("name"); name && name->as<std::string>())
            region.name = *name->as<std::string>();
        const auto *outlines = entry.member("outlines") ? entry.member("outlines")->as<json::Array>() : nullptr;
        if (!outlines)
            continue;
        for (const auto &one : *outlines) {
            kernel::Outline outline;
            std::vector<std::string> ids;
            for (const auto &piece : one.as<json::Array>() ? *one.as<json::Array>() : json::Array{}) {
                const auto *id = piece.member("id");
                ids.push_back(id && id->as<std::string>() ? *id->as<std::string>() : std::string());
                if (const auto n = numbers_of(piece.member("line"), 4); !n.empty())
                    outline.emplace_back(kernel::Line{{n[0], n[1]}, {n[2], n[3]}});
                else if (const auto a = numbers_of(piece.member("arc"), 6); !a.empty())
                    outline.emplace_back(kernel::Arc{{a[0], a[1]}, {a[2], a[3]}, {a[4], a[5]}});
                else if (const auto c = numbers_of(piece.member("circle"), 3); !c.empty())
                    outline.emplace_back(kernel::Circle{{c[0], c[1]}, c[2]});
                else if (const auto z = numbers_of(piece.member("bezier"), 12); !z.empty())
                    outline.emplace_back(kernel::Bezier{{{{z[0], z[1]}, {z[2], z[3]}, {z[4], z[5]}, {z[6], z[7]}}}, {z[8], z[9], z[10], z[11]}});
            }
            if (region.pieces.empty())
                region.profile.outer = std::move(outline);
            else
                region.profile.holes.push_back(std::move(outline));
            region.pieces.push_back(std::move(ids));
        }
        regions.push_back(std::move(region));
    }
    return regions;
}

kernel::Result<Solid> extrude(const Inputs &inputs) {
    const auto &step = inputs.step;
    if (!step.references.contains("regions"))
        return block(inputs);
    const auto plane = plane_of(inputs);
    if (!plane)
        return plane.failure();
    const auto regions = regions_from(reference(step, "regions"), *plane);
    if (regions.empty())
        return Failure{Error::bad_input, "It has no region to extrude."};
    features::ExtrudeParams params{.distance = value(step, "distance"),
                                   .taper = value(step, "taper"),
                                   .direction = direction_of(reference(step, "direction")),
                                   .distance2 = value(step, "distance2"),
                                   .offset = value(step, "offset"),
                                   .reverse = reference(step, "reverse") == "yes"};
    if (!reference(step, "toFace").empty()) {
        const auto reach = to_face(inputs, regions.front().profile);
        if (!reach)
            return reach.failure();
        params.direction = features::Direction::one_side;
        params.reverse = *reach < 0;
        params.distance = std::abs(*reach) - params.offset;
        if (params.distance <= 0.001)
            return Failure{Error::zero_distance, "The face where it is to end is where it starts."};
    }
    const auto tool = features::extrude(regions, params, step.id);
    if (!tool)
        return tool.failure();
    return combined(inputs, *tool);
}

kernel::Result<Solid> push_pull(const Inputs &inputs) {
    if (!inputs.body)
        return Failure{Error::bad_input, "There is no body before it."};
    std::vector<std::uint32_t> faces;
    for (const auto &pick : inputs.picks)
        for (const auto number : pick.numbers)
            if (std::find(faces.begin(), faces.end(), number) == faces.end())
                faces.push_back(number);
    const auto made = kernel::push_faces_traced(inputs.body->shape, faces, value(inputs.step, "distance"));
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&inputs.body->faces}), inputs.body->tolerance};
}

} // namespace eval::model_steps
