#include "core/assembly/interference_json.h"

#include "core/assembly/lists.h"
#include "core/eval/model_steps.h"

#include <cmath>
#include <utility>
#include <vector>

namespace assembly {

json::Value point_json(const Vec3 &at) { return eval::model_steps::numbers({at.x, at.y, at.z}); }

json::Object pair_json(const Pair &pair) {
    return {{"first", {pair.first}}, {"second", {pair.second}}, {"firstName", {pair.first_name}}, {"secondName", {pair.second_name}}};
}

json::Object overlap_json(const Overlap &one) {
    auto its = pair_json(one);
    its.emplace("volume", json::Value{one.volume});
    its.emplace("at", point_json(middle(one.box)));
    its.emplace("low", point_json(one.box.low));
    its.emplace("high", point_json(one.box.high));
    json::Array corners;
    for (const auto &triangle : one.triangles)
        for (const auto &corner : triangle)
            for (const double number : {corner.x, corner.y, corner.z})
                corners.push_back({std::round(number * 1e4) / 1e4});
    its.emplace("triangles", json::Value{std::move(corners)});
    if (!one.why.empty())
        its.emplace("why", json::Value{one.why});
    return its;
}

json::Value overlaps_json(const std::vector<Overlap> &all) {
    json::Array list;
    for (const auto &one : all)
        list.push_back({overlap_json(one)});
    return {std::move(list)};
}

json::Value unchecked_json(const std::vector<Unchecked> &all) {
    json::Array list;
    for (const auto &one : all)
        list.push_back({json::Object{{"id", {one.id}}, {"name", {one.name}}, {"reason", {one.reason}}}});
    return {std::move(list)};
}

json::Value stand_json(const std::vector<std::pair<std::string, At>> &all) {
    json::Array list;
    for (const auto &[instance, at] : all)
        list.push_back({json::Object{{"instance", {instance}}, {"at", numbers(at)}}});
    return {std::move(list)};
}

} // namespace assembly
