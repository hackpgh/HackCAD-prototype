/**
 * @file
 * A display from seven readings (R-ELEC-038): the picture of most displays is not in the middle of their glass or board, so a window for it
 * needs its place as well as its size.
 */
#include "core/library/display.h"

#include "core/library/electronic.h"
#include "core/library/part.h"
#include "core/library/plain_file.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace library {
namespace {

using json::Array;
using json::Object;
using json::Value;
using namespace plain;

/** How far a picture may reach over the edge through rounding, in mm: less than anybody measures. */
constexpr double SAME = 1e-6;

/** The readings in the order in which they are taken (C3), as the schema names them. */
constexpr std::array READINGS = {"width", "height", "thickness", "pictureWidth", "pictureHeight", "left", "top"};

/** A reading that cannot be: which one, what is wrong, and a length for the sentence. */
struct Fault {
    std::string kind, field;
    double amount = 0;
};

/** What a member has read so far; nothing for what is not read yet. */
struct Readings {
    std::optional<double> width, height, thickness, picture_width, picture_height, left, top;
};

/** The first reading that cannot be (C5). */
std::optional<Fault> fault_in(const Value &described, const Readings &read) {
    for (const auto *name : READINGS)
        if (const auto value = number_in(described, name)) {
            const std::string_view which = name;
            if (which == "left" || which == "top" ? *value < 0 : *value <= 0)
                return Fault{.kind = which == "left" || which == "top" ? "negative" : "nothing", .field = name};
        }
    if (read.width && read.picture_width && *read.picture_width > *read.width + SAME)
        return Fault{"wider", "pictureWidth", *read.width};
    if (read.height && read.picture_height && *read.picture_height > *read.height + SAME)
        return Fault{"higher", "pictureHeight", *read.height};
    const auto past = [](const auto &from, const auto &size, const auto &edge) { return from && size && edge ? *from + *size - *edge : 0; };
    if (const double right = past(read.left, read.picture_width, read.width); right > SAME)
        return Fault{"right", "left", rounded(right)};
    if (const double bottom = past(read.top, read.picture_height, read.height); bottom > SAME)
        return Fault{"bottom", "top", rounded(bottom)};
    return std::nullopt;
}

/** The part file: a plain block as large as the display, that knows where its picture is. */
Value display_file(const std::string &id, const Value &described, const Readings &read, const Picture &picture) {
    const double x = *read.width / 2, y = *read.height / 2;
    const std::array corners = {at(-x, -y), at(x, -y), at(x, y), at(-x, y)};
    Array lines;
    for (std::size_t i = 0; i < corners.size(); ++i)
        lines.push_back({Object{{"id", text("line-" + std::to_string(i + 1))}, {"kind", text("line")}, {"start", corners[i]}, {"end", corners[(i + 1) % corners.size()]}}});
    Object electronic{{"prefix", text("DS")},
                      {"word", text("DISPLAY")},
                      {"bare", {true}},
                      {"pins", {Array{}}},
                      {"outline", {Array{corners.begin(), corners.end()}}},
                      {"height", {rounded(*read.thickness)}},
                      {"board", {Object{{"thickness", {rounded(*read.thickness)}}}}},
                      {"picture", {Object{{"width", {rounded(picture.width)}}, {"height", {rounded(picture.height)}}, {"right", {rounded(picture.right)}}, {"up", {rounded(picture.up)}}}}}};
    return {Object{{"format", {static_cast<double>(FORMAT)}},
                   {"id", text(id)},
                   {"version", text("1.0.0")},
                   {"name", text(text_in(described, "name"))},
                   {"shelf", text(DISPLAY_SHELF)},
                   {"connectors", axis_and_seat()},
                   {"footprint", {Array{}}},
                   {"electronic", {std::move(electronic)}},
                   {"metadata", {Object{{"source", text("Measured by me, " + text_in(described, "date"))}, {"tags", {Array{text("display"), text("screen"), text("measured")}}}, {"bought", {true}}}}},
                   {"part", part_of("display", {sketch(1, std::move(lines)), extrude(1, {text("line-1+line-2+line-3+line-4")}, *read.thickness, false, nullptr)})}}};
}

} // namespace

Value measured_display(const Value &described) {
    const Readings read{.width = number_in(described, "width"),
                        .height = number_in(described, "height"),
                        .thickness = number_in(described, "thickness"),
                        .picture_width = number_in(described, "pictureWidth"),
                        .picture_height = number_in(described, "pictureHeight"),
                        .left = number_in(described, "left"),
                        .top = number_in(described, "top")};
    const auto missing = std::ranges::find_if(READINGS, [&](const char *name) { return !number_in(described, name); });
    const auto fault = fault_in(described, read);
    const auto id = id_in(described);
    Object answer{{"missing", text(missing != READINGS.end() ? *missing : id.empty() ? "name" : "")}, {"id", text(id)}, {"file", text({})}};
    if (fault)
        answer["fault"] = {Object{{"kind", text(fault->kind)}, {"field", text(fault->field)}, {"amount", {fault->amount}}}};
    if (fault || missing != READINGS.end())
        return {std::move(answer)};
    const Picture picture{.width = *read.picture_width,
                          .height = *read.picture_height,
                          .right = rounded(*read.left + *read.picture_width / 2 - *read.width / 2), // C4
                          .up = rounded(*read.height / 2 - *read.top - *read.picture_height / 2)};
    answer["right"] = {picture.right};
    answer["up"] = {picture.up};
    if (!id.empty())
        answer["file"] = text(json::write_lines(display_file(id, described, read, picture)));
    return {std::move(answer)};
}

} // namespace library
