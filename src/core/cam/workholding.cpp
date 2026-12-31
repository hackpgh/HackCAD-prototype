#include "core/cam/workholding.h"

#include "core/json_fields.h"

#include <string>
#include <utility>

namespace core::cam {

using json_fields::number_of;
using json_fields::text_of;

// trace: R-CAM-022.C1
json::Value to_json(const Workholding &holding) {
    json::Object object{{"kind", {holding.kind}}};
    if (holding.kind == "clamps") {
        json::Array clamps;
        for (const auto &one : holding.clamps)
            clamps.push_back({json::Object{{"x", {one.x}}, {"y", {one.y}}, {"width", {one.width}}, {"depth", {one.depth}}, {"height", {one.height}}}});
        object.emplace("clamps", json::Value{std::move(clamps)});
    }
    if (holding.kind == "vise") {
        object.emplace("jaw", json::Value{json::Object{{"width", {holding.jaw_width}}, {"height", {holding.jaw_height}}}});
        if (holding.face)
            object.emplace("face", *holding.face);
    }
    if (!holding.confirmed.empty())
        object.emplace("confirmed", json::Value{holding.confirmed});
    return json_fields::joined(holding.unknown, std::move(object));
}

Workholding workholding_of(const json::Value &value) {
    Workholding result{.kind = text_of(value, "kind"), .confirmed = text_of(value, "confirmed"), .unknown = json_fields::others(value, {"kind", "clamps", "jaw", "face", "confirmed"})};
    if (const auto *clamps = value.member("clamps"); clamps && clamps->as<json::Array>())
        for (const auto &one : *clamps->as<json::Array>())
            result.clamps.push_back({.x = number_of(one, "x", 0), .y = number_of(one, "y", 0), .width = number_of(one, "width", 0), .depth = number_of(one, "depth", 0), .height = number_of(one, "height", 0)});
    if (const auto *jaw = value.member("jaw")) {
        result.jaw_width = number_of(*jaw, "width", result.jaw_width);
        result.jaw_height = number_of(*jaw, "height", result.jaw_height);
    }
    if (const auto *face = value.member("face"))
        result.face = *face;
    return result;
}

} // namespace core::cam
