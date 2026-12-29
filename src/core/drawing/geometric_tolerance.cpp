#include "core/drawing/geometric_tolerance.h"

#include "core/json_fields.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using json_fields::number_of;
using json_fields::text_of;
using kernel::Form;

/** Two directions count as parallel or square when the cosine is off by no more than this, about a tenth of a degree. */
constexpr double ALIGNED = 2e-3;

bool is_round(Form form) { return form == Form::cylinder || form == Form::cone || form == Form::sphere; }

/** How a face lies to a datum: 1 when their planes or axes are parallel, 0 when they are at right angles. */
std::optional<double> parallel_to(const FaceForm &face, const FaceForm &datum) {
    if (!face.direction || !datum.direction)
        return std::nullopt;
    const auto &a = *face.direction, &b = *datum.direction;
    const double cosine = std::abs(a.x * b.x + a.y * b.y + a.z * b.z);
    // A plane has a normal, a cylinder an axis: between one of each a small angle of these means at right angles.
    return (face.form == Form::flat) == (datum.form == Form::flat) ? cosine : std::sqrt(std::max(0.0, 1 - cosine * cosine));
}

} // namespace

bool GeometricTolerance::operator==(const GeometricTolerance &other) const { return json::write(to_json(*this)) == json::write(to_json(other)); }

const std::vector<Characteristic> &characteristics() {
    static const std::vector<Characteristic> all{
        {"flatness", "Flatness", "The whole face lies between two flat planes this far apart.", false},
        {"circularity", "Circularity", "Every slice across the round face lies between two circles this far apart.", false},
        {"perpendicularity", "Perpendicularity", "The face or the axis is square to the datum, within this distance.", true},
        {"parallelism", "Parallelism", "The face or the axis keeps the same distance to the datum, within this value.", true},
        {"position", "Position", "The axis of the hole or pin lies in a round zone of this diameter around its exact place.", true},
        {"runout", "Runout", "A gauge held against the face moves no more than this while the part turns about the datum.", true},
    };
    return all;
}

const Characteristic *characteristic_named(std::string_view id) {
    const auto &all = characteristics();
    const auto found = std::find_if(all.begin(), all.end(), [&](const auto &one) { return one.id == id; });
    return found == all.end() ? nullptr : &*found;
}

std::string misfit(std::string_view characteristic, const FaceForm &face) {
    if (characteristic == "flatness" && face.form != Form::flat)
        return "Flatness is for flat faces · Try Circularity for a round one";
    if (characteristic == "circularity" && !is_round(face.form))
        return "Circularity is for round faces · Try Flatness for a flat one";
    if (characteristic == "position" && face.form != Form::cylinder)
        return "Position is for the axis of a hole or a pin · Pick its round face";
    if ((characteristic == "perpendicularity" || characteristic == "parallelism") && face.form != Form::flat && face.form != Form::cylinder)
        return "This is for flat faces, holes and pins · Pick one of those";
    if (characteristic == "runout" && face.form != Form::flat && !is_round(face.form))
        return "Runout is for round faces and the flat faces at their ends";
    return {};
}

std::string misfit(std::string_view characteristic, const FaceForm &face, const std::vector<std::string> &letters, const std::vector<FaceForm> &datums) {
    const auto *rule = characteristic_named(characteristic);
    if (!rule)
        return "There is no such tolerance";
    const std::string name = rule->name;
    if (!rule->datum)
        return letters.empty() ? std::string() : name + " needs no datum";
    if (letters.empty())
        return name + " is measured from a datum · Pick a datum face first";
    if (letters.size() > MOST_DATUMS)
        return "A frame has at most three datums";
    for (std::size_t i = 0; i < letters.size(); ++i)
        if (std::find(letters.begin(), letters.begin() + static_cast<std::ptrdiff_t>(i), letters[i]) != letters.begin() + static_cast<std::ptrdiff_t>(i))
            return "Datum " + letters[i] + " is in the frame twice";
    if (datums.empty())
        return {};
    const auto parallel = parallel_to(face, datums.front());
    if (characteristic == "perpendicularity" && parallel && *parallel > ALIGNED)
        return "This face is not square to datum " + letters.front();
    if (characteristic == "parallelism" && parallel && *parallel < 1 - ALIGNED)
        return "This face is not parallel to datum " + letters.front();
    if (characteristic == "runout" && datums.front().form != Form::cylinder)
        return "Runout is measured while the part turns · Datum " + letters.front() + " must be a round face";
    return {};
}

bool around_axis(std::string_view characteristic, Form form) {
    return form == Form::cylinder && (characteristic == "position" || characteristic == "perpendicularity" || characteristic == "parallelism");
}

json::Value to_json(const GeometricTolerance &one) {
    json::Object known{{"id", {one.id}},
                       {"view", {one.view}},
                       {"characteristic", {one.characteristic}},
                       {"value", {one.value}},
                       {"face", attach::to_json(one.face)},
                       {"x", {one.x}},
                       {"y", {one.y}}};
    if (!one.datums.empty()) {
        json::Array datums;
        for (const auto &letter : one.datums)
            datums.push_back({letter});
        known.emplace("datums", json::Value{std::move(datums)});
    }
    return json_fields::joined(one.unknown, std::move(known));
}

GeometricTolerance geometric_tolerance_of(const json::Value &value) {
    GeometricTolerance one{.id = text_of(value, "id"),
                           .view = text_of(value, "view"),
                           .characteristic = text_of(value, "characteristic"),
                           .value = number_of(value, "value", 0),
                           .face = attach::part_name_from(value.member("face")).value_or(attach::PartName{}),
                           .x = number_of(value, "x", 0),
                           .y = number_of(value, "y", 0),
                           .unknown = json_fields::others(value, {"id", "view", "characteristic", "value", "face", "datums", "x", "y"})};
    if (const auto *datums = value.member("datums"); datums && datums->as<json::Array>())
        for (const auto &letter : *datums->as<json::Array>())
            if (const auto *text = letter.as<std::string>())
                one.datums.push_back(*text);
    return one;
}

} // namespace core::drawing
