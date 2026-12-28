#include "core/drawing/dimension.h"

#include "core/attach/attachment.h"
#include "core/json_fields.h"
#include "core/naming/stored.h"

#include <cstddef>
#include <numbers>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using json_fields::joined;
using json_fields::number_of;
using json_fields::others;
using json_fields::text_of;
using json_fields::yes;

constexpr const char *FORMS[] = {"straight", "diameter", "radius", "angle"};

json::Value points_json(const std::vector<kernel::Point2> &points) {
    json::Array array;
    for (const auto &point : points) {
        array.push_back({point.x});
        array.push_back({point.y});
    }
    return {std::move(array)};
}

std::vector<kernel::Point2> points_of(const json::Value &value, std::string_view name) {
    std::vector<kernel::Point2> points;
    const auto *found = value.member(name);
    const auto *array = found ? found->as<json::Array>() : nullptr;
    for (std::size_t i = 0; array && i + 1 < array->size(); i += 2) {
        const auto *x = (*array)[i].as<double>(), *y = (*array)[i + 1].as<double>();
        if (x && y)
            points.push_back({*x, *y});
    }
    return points;
}

kernel::Point2 pair_of(const json::Value &value, std::string_view name) {
    const auto points = points_of(value, name);
    return points.empty() ? kernel::Point2{} : points.front();
}

/** Every entry of a list, read by a function. */
template <typename Read> auto list_of(const json::Value &value, std::string_view name, Read read) {
    std::vector<decltype(read(value))> result;
    if (const auto *found = value.member(name); found && found->as<json::Array>())
        for (const auto &one : *found->as<json::Array>())
            result.push_back(read(one));
    return result;
}

template <typename One> json::Value list_json(const std::vector<One> &list) {
    json::Array array;
    for (const auto &one : list)
        array.push_back(to_json(one));
    return {std::move(array)};
}

} // namespace

json::Value to_json(const Anchor &anchor) {
    json::Object object{{"kind", {std::string(anchor.corner ? "corner" : "edge")}}, {"feature", {anchor.feature}}, {"path", {anchor.path}}};
    if (!anchor.other.empty())
        object.emplace("other", json::Value{anchor.other});
    if (anchor.seen)
        object.emplace("seen", naming::to_json(*anchor.seen));
    if (anchor.corner)
        object.emplace("at", attach::to_json(anchor.at));
    return {std::move(object)};
}

Anchor anchor_of(const json::Value &value) {
    Anchor anchor{.corner = text_of(value, "kind") == "corner", .feature = text_of(value, "feature"), .path = text_of(value, "path"), .other = text_of(value, "other")};
    if (const auto *seen = value.member("seen"))
        anchor.seen = naming::fingerprint_from(*seen);
    anchor.at = attach::vector_from(value.member("at")).value_or(kernel::Vec3{});
    return anchor;
}

json::Value to_json(const Source &source) { return {json::Object{{"feature", {source.feature}}, {"size", {source.size}}}}; }

Source source_of(const json::Value &value) { return {text_of(value, "feature"), text_of(value, "size")}; }

json::Value to_json(const Label &label) {
    json::Object object{{"along", {label.along}}, {"across", {label.across}}};
    if (label.below)
        object.emplace("below", json::Value{true});
    return {std::move(object)};
}

Label label_of(const json::Value &value) {
    return {.along = number_of(value, "along", 0), .across = number_of(value, "across", 0), .below = yes(value, "below", false)};
}

json::Value to_json(const Measured &measured) {
    json::Object object{{"form", {std::string(FORMS[static_cast<int>(measured.form)])}}, {"value", {measured.value}}};
    if (!measured.first.empty()) {
        object.emplace("first", points_json(measured.first));
        object.emplace("second", points_json(measured.second));
    }
    if (measured.form == Measured::Form::straight)
        object.emplace("way", points_json({measured.way}));
    else
        object.emplace("centre", points_json({measured.centre}));
    if (measured.points)
        object.emplace("points", json::Value{true});
    if (measured.round)
        object.emplace("round", json::Value{true});
    if (measured.radius > 0) {
        object.emplace("radius", json::Value{measured.radius});
        object.emplace("start", json::Value{measured.start});
        object.emplace("sweep", json::Value{measured.sweep});
    }
    if (measured.count > 1)
        object.emplace("count", json::Value{static_cast<double>(measured.count)});
    if (!measured.more.empty()) {
        json::Array more;
        for (const auto &extra : measured.more) {
            json::Object one{{"kind", {extra.kind}}, {"value", {extra.value}}, {"angle", {extra.angle}}, {"text", {extra.text}}};
            if (extra.tolerance)
                one.emplace("tolerance", tolerance::to_json(*extra.tolerance));
            more.push_back({std::move(one)});
        }
        object.emplace("more", json::Value{std::move(more)});
    }
    if (measured.tolerance)
        object.emplace("tolerance", tolerance::to_json(*measured.tolerance));
    return {std::move(object)};
}

Measured measured_of(const json::Value &value) {
    Measured measured;
    const auto form = text_of(value, "form");
    for (int i = 0; i < 4; ++i)
        if (form == FORMS[i])
            measured.form = static_cast<Measured::Form>(i);
    measured.first = points_of(value, "first");
    measured.second = points_of(value, "second");
    measured.way = pair_of(value, "way");
    measured.points = yes(value, "points", false);
    measured.round = yes(value, "round", false);
    measured.centre = pair_of(value, "centre");
    measured.radius = number_of(value, "radius", 0);
    measured.start = number_of(value, "start", 0);
    measured.sweep = number_of(value, "sweep", 0);
    measured.value = number_of(value, "value", 0);
    measured.count = static_cast<int>(number_of(value, "count", 1));
    measured.more = list_of(value, "more", [](const json::Value &one) {
        Extra extra{.kind = text_of(one, "kind"), .value = number_of(one, "value", 0), .angle = number_of(one, "angle", 0), .text = text_of(one, "text")};
        if (const auto *kept = one.member("tolerance"))
            extra.tolerance = tolerance::read(*kept, extra.value);
        return extra;
    });
    if (const auto *kept = value.member("tolerance"))
        measured.tolerance = tolerance::read(*kept, amount_of(measured));
    return measured;
}

double amount_of(const Measured &measured) {
    return measured.form == Measured::Form::angle ? measured.value * 180 / std::numbers::pi : measured.value;
}

json::Value to_json(const SheetDimension &dimension) {
    json::Object known{{"id", {dimension.id}}, {"view", {dimension.view}}, {"label", to_json(dimension.label)}, {"last", to_json(dimension.last)}};
    if (!dimension.of.empty())
        known.emplace("of", list_json(dimension.of));
    if (!dimension.sources.empty())
        known.emplace("sources", list_json(dimension.sources));
    if (dimension.turn != 0)
        known.emplace("turn", json::Value{static_cast<double>(dimension.turn)});
    return joined(dimension.unknown, std::move(known));
}

SheetDimension dimension_of(const json::Value &value) {
    SheetDimension dimension;
    dimension.id = text_of(value, "id");
    dimension.view = text_of(value, "view");
    dimension.of = list_of(value, "of", &anchor_of);
    dimension.sources = list_of(value, "sources", &source_of);
    dimension.turn = static_cast<int>(number_of(value, "turn", 0));
    if (const auto *label = value.member("label"))
        dimension.label = label_of(*label);
    if (const auto *last = value.member("last"))
        dimension.last = measured_of(*last);
    dimension.unknown = others(value, {"id", "view", "of", "sources", "turn", "label", "last"});
    return dimension;
}

} // namespace core::drawing
