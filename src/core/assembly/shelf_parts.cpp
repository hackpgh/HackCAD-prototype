#include "core/assembly/shelf_parts.h"

#include "core/assembly/instances.h"
#include "core/assembly/mate_frames.h"
#include "core/command_support.h"
#include "core/eval/model_library.h"
#include "core/features/fits.h"
#include "core/kernel/face.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {

using core::Model;
using kernel::Motion;
using kernel::Vec3;

namespace {
/** Bodies that share less, in mm³, only touch. */
constexpr double TOUCH = 0.01;
} // namespace

Vec3 column(const Motion &at, std::size_t which) { return {at.turn[which], at.turn[3 + which], at.turn[6 + which]}; }

std::shared_ptr<const core::Part> part_with(const Model &model, std::string_view id) {
    const auto at = std::ranges::find_if(model.parts, [&](const auto &one) { return one->id == id; });
    return at == model.parts.end() ? nullptr : *at;
}

std::shared_ptr<const core::Feature> library_part_of(const Model &model, const std::string &source) {
    if (const auto part = part_with(model, source))
        for (const auto &feature : part->features)
            if (feature->type == "library_part" && !feature->suppressed && !feature->params.contains("joint"))
                return feature;
    return nullptr;
}

Motion own_place(const core::Feature &feature) {
    const auto found = feature.params.find("at");
    const auto *list = found == feature.params.end() ? nullptr : found->second.as<json::Array>();
    if (!list || list->size() != 12)
        return {};
    At at{};
    std::ranges::transform(*list, at.begin(), [](const json::Value &number) { return number.as<double>() ? *number.as<double>() : 0; });
    return motion_of(at);
}

double ShelfPart::value(std::string_view name) const {
    const auto found = values.find(name);
    return found == values.end() ? 0 : found->second;
}

bool ShelfPart::tagged(std::string_view tag) const { return std::ranges::find(part.tags, tag) != part.tags.end(); }

std::optional<Motion> ShelfPart::connector(std::string_view name) const {
    const auto found = std::ranges::find_if(part.connectors, [&](const auto &one) { return one.name == name; });
    if (found == part.connectors.end())
        return std::nullopt;
    const auto place = library::place_of(*found, part, size, settings);
    const auto *point = std::get_if<Vec3>(&place);
    if (!point)
        return std::nullopt;
    const Vec3 way = unit({found->direction[0], found->direction[1], found->direction[2]});
    return kernel::then(motion_of(frame_of(*point, way, kernel::level_axis(way))), at);
}

std::optional<ShelfPart> shelf_part(const Model &model, const eval::Plan &plan, const std::string &source) {
    const auto feature = library_part_of(model, source);
    if (!feature)
        return std::nullopt;
    for (const auto *body : bodies_of(plan, source)) {
        if (body->steps.empty() || body->steps.front().id != feature->id)
            continue;
        const auto &step = body->steps.front();
        auto its = eval::model_library::part_of(step);
        const auto size = step.references.find("size");
        if (!its || size == step.references.end())
            return std::nullopt;
        ShelfPart part{.body = body->id, .part = *std::move(its), .size = size->second, .settings = eval::model_library::settings_of(step), .values = {}, .at = own_place(*feature)};
        auto values = library::values_of(part.part, part.size, part.settings);
        if (auto *known = std::get_if<0>(&values))
            part.values = std::move(*known);
        return part;
    }
    return std::nullopt;
}

std::optional<ShelfPart> shelf_part_at(const Model &model, const std::string &parent, const std::string &place) {
    const auto there = reached(model, parent, place);
    const auto step = there ? library_part_of(model, there->instance->source) : nullptr;
    return step ? shelf_part(model, eval::plan_of(model, step->id), there->instance->source) : std::nullopt;
}

std::optional<Motion> stands_in(const Model &model, const std::string &parent, const std::string &place) {
    const auto there = reached(model, parent, place);
    const auto body = find(model, place.substr(0, place.find('/')));
    if (!there || !body)
        return std::nullopt;
    return kernel::then(there->in_body, motion_of(body->at));
}

std::optional<Box> box_in(const Model &model, const core::attach::Bodies &bodies, const std::string &parent, const std::string &place,
                          const Motion &into) {
    const auto there = reached(model, parent, place);
    const auto stands = stands_in(model, parent, place);
    if (!there || !stands)
        return std::nullopt;
    const auto at = kernel::then(*stands, into);
    std::optional<Box> all;
    const auto plan = eval::plan_of(model);
    for (const auto *body : bodies_of(plan, there->instance->source)) {
        const auto shape = bodies(body->id);
        const auto placed = shape ? kernel::placed(shape->shape(), at) : kernel::Result<kernel::Made>(kernel::Failure{});
        const auto size = placed ? kernel::bounding_box(placed->shape) : kernel::Result<kernel::Measures>(kernel::Failure{});
        if (size)
            all = all ? around(*all, {size->low, size->high}) : Box{size->low, size->high};
    }
    return all;
}

std::string way_to(const Model &model, const std::string &parent, const std::string &instance) {
    for (const auto &one : model.instances) {
        if (one->parent != parent)
            continue;
        if (one->id == instance)
            return instance;
        if (find_group(model, one->source))
            if (const auto inner = way_to(model, one->source, instance); !inner.empty())
                return one->id + "/" + inner;
    }
    return {};
}

std::string fasten(Model &model, const std::string &parent, const std::string &still, const std::string &moving) {
    Mate joint{.id = "mate-" + core::command_support::next_number(model, "mate"), .parent = parent, .type = solver::Type::fastened,
               .still = End{.place = still}, .moving = End{.place = moving}};
    joint.still.frame = at_of(kernel::then(*stands_in(model, parent, moving), back(*stands_in(model, parent, still))));
    model.mates.push_back(std::make_shared<const Mate>(joint));
    return joint.id;
}

json::Object shelf_source(const json::Value &given) {
    json::Object file{{"file", *given.member("file")}};
    if (const auto *size = given.member("size"))
        file.emplace("size", *size);
    return {{"library", json::Value{std::move(file)}}};
}

std::vector<Met> met_by(const PlacedParts &all, const kernel::Shape &shape, const std::function<bool(const PlacedBody &)> &skip) {
    std::vector<Met> met;
    const auto size = kernel::bounding_box(shape);
    if (!size)
        return met;
    const Box around{size->low, size->high};
    for (const auto &other : all.bodies) {
        if (!other.solid || skip(other) || !share(around, other.box, 0) || std::ranges::find(met, other.path, &Met::path) != met.end())
            continue;
        const auto its = kernel::placed(other.solid->shape, other.at);
        if (!its)
            continue;
        const auto common = kernel::combine(kernel::Boolean::intersect, shape, its->shape);
        const auto measured = common ? kernel::measure(*common) : kernel::Result<kernel::Measures>(common.failure());
        if (measured && measured->volume > TOUCH)
            met.push_back({other.path, other.name});
    }
    return met;
}

std::string mm(double length) { return features::number_text(std::round(length * 100) / 100) + " mm"; }

std::string listed(const std::vector<std::string> &names) {
    std::string all;
    for (std::size_t i = 0; i < names.size(); ++i)
        all += (i == 0 ? "" : i + 1 == names.size() ? " and " : ", ") + names[i];
    return all;
}

} // namespace assembly
