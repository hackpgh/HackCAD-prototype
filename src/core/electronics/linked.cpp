#include "core/electronics/linked.h"

#include "core/artwork/outlines.h"
#include "core/electronics/board.h"
#include "core/json_fields.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::joined;
using json_fields::number_of;
using json_fields::others;
using json_fields::text_of;
using json_fields::yes;
using kernel::Point2;

/** No place on a board is further from its middle, and no size larger. */
constexpr double FAR = 20000;

/** A list of records as JSON. */
template <typename T, typename Write> json::Value list_json(const std::vector<T> &all, Write write) {
    json::Array list;
    list.reserve(all.size());
    for (const auto &one : all)
        list.push_back(write(one));
    return {std::move(list)};
}

/** The entries of a list; none when it is missing. */
template <typename Read> void each(const json::Value &value, std::string_view name, Read read) {
    const auto *found = value.member(name);
    if (const auto *list = found ? found->as<json::Array>() : nullptr)
        for (const auto &one : *list)
            read(one);
}

std::optional<Point2> point_in(const json::Value &value, std::string_view name) {
    const auto *found = value.member(name);
    const auto *pair = found ? found->as<json::Array>() : nullptr;
    if (!pair || pair->size() != 2 || !(*pair)[0].as<double>() || !(*pair)[1].as<double>())
        return std::nullopt;
    return Point2{*(*pair)[0].as<double>(), *(*pair)[1].as<double>()};
}

Point2 place_in(const json::Value &value, std::string_view name) { return point_in(value, name).value_or(Point2{}); }

json::Value rim_text(const LinkedRim &one) {
    auto value = rim_json(one.rim);
    auto fields = *value.as<json::Object>();
    fields.emplace("keys", list_json(one.keys, [](const std::string &key) { return json::Value{key}; }));
    return {std::move(fields)};
}

std::optional<LinkedRim> rim_in(const json::Value &value) {
    auto rim = rim_from(value);
    if (!rim || rim->line.empty() || rim->line.size() > MOST_ON_BOARD)
        return std::nullopt;
    LinkedRim result{std::move(*rim), json_fields::texts(value.member("keys"))};
    result.keys.resize(result.rim.line.size());
    return result;
}

json::Value pad_json(const LinkedPad &pad) {
    json::Object fields{{"id", {pad.id}}, {"key", {pad.key}}, {"number", {pad.number}}, {"net", {pad.net}},     {"at", point_json(pad.at)}, {"width", {pad.width}},
                        {"height", {pad.height}}, {"shape", {pad.shape}}, {"turn", {pad.turn}}};
    if (pad.hole_width > 0) {
        fields.emplace("hole_at", point_json(pad.hole_at));
        fields.emplace("hole_width", json::Value{pad.hole_width});
        fields.emplace("hole_height", json::Value{pad.hole_height});
    }
    return {std::move(fields)};
}

LinkedPad pad_in(const json::Value &value) {
    LinkedPad pad{.id = text_of(value, "id"),
                  .key = text_of(value, "key"),
                  .number = text_of(value, "number"),
                  .net = text_of(value, "net"),
                  .at = place_in(value, "at"),
                  .width = number_of(value, "width", 0),
                  .height = number_of(value, "height", 0),
                  .shape = text_of(value, "shape"),
                  .turn = number_of(value, "turn", 0),
                  .hole_at = {},
                  .hole_width = number_of(value, "hole_width", 0),
                  .hole_height = number_of(value, "hole_height", 0)};
    pad.hole_at = point_in(value, "hole_at").value_or(pad.at);
    return pad;
}

json::Value part_json(const LinkedPart &part) {
    json::Object fields{{"id", {part.id}},
                        {"key", {part.key}},
                        {"name", {part.name}},
                        {"value", {part.value}},
                        {"footprint", {part.footprint}},
                        {"at", point_json(part.at)},
                        {"rotation", {part.rotation}},
                        {"side", {part.top ? "top" : "bottom"}},
                        {"pads", list_json(part.pads, pad_json)},
                        {"holes", list_json(part.holes, [](const LinkedBore &hole) { return json::Value{json::Object{{"id", {hole.id}}, {"key", {hole.key}}, {"at", point_json(hole.bore.at)}, {"size", {hole.bore.size}}}}; })},
                        {"outline", points_json(part.outline)},
                        {"height", {part.height}},
                        {"estimated", {part.estimated}},
                        {"connector", {part.connector}}};
    if (!part.shape.empty())
        fields.emplace("shape", json::Value{part.shape});
    return {std::move(fields)};
}

LinkedPart part_in(const json::Value &value) {
    LinkedPart part{.id = text_of(value, "id"),
                    .key = text_of(value, "key"),
                    .name = text_of(value, "name"),
                    .value = text_of(value, "value"),
                    .footprint = text_of(value, "footprint"),
                    .at = place_in(value, "at"),
                    .rotation = number_of(value, "rotation", 0),
                    .top = text_of(value, "side") != "bottom",
                    .pads = {},
                    .holes = {},
                    .outline = points_of(value.member("outline")),
                    .height = number_of(value, "height", ESTIMATED_HEIGHT),
                    .estimated = yes(value, "estimated", true),
                    .shape = text_of(value, "shape"),
                    .connector = yes(value, "connector", false)};
    each(value, "pads", [&](const json::Value &one) { part.pads.push_back(pad_in(one)); });
    each(value, "holes", [&](const json::Value &one) { part.holes.push_back({text_of(one, "id"), text_of(one, "key"), {place_in(one, "at"), number_of(one, "size", 0)}}); });
    return part;
}

bool fits(double number) { return std::abs(number) <= FAR; }
bool fits(Point2 point) { return fits(point.x) && fits(point.y); }
bool is_size(double number) { return number > 0 && number <= FAR; }

/** Why a part that was read cannot be on a board; empty when it can. */
std::string fault_of(const LinkedPart &part) {
    if (!fits(part.at) || !fits(part.rotation) || !is_size(part.height))
        return "has a place or a height that cannot be";
    if (part.outline.size() < 3 || part.outline.size() > MOST_CORNERS || !std::ranges::all_of(part.outline, [](Point2 point) { return fits(point); }))
        return "has no outline that can be used";
    for (const auto &pad : part.pads)
        if (!fits(pad.at) || !fits(pad.hole_at) || !fits(pad.turn) || !is_size(pad.width) || !is_size(pad.height) || pad.hole_width < 0 || pad.hole_height < 0 ||
            !fits(pad.hole_width) || !fits(pad.hole_height) || (pad.hole_width > 0) != (pad.hole_height > 0))
            return "has a pad with a place or a size that cannot be";
    if (!std::ranges::all_of(part.holes, [](const LinkedBore &hole) { return fits(hole.bore.at) && is_size(hole.bore.size); }))
        return "has a hole with a place or a size that cannot be";
    return {};
}

/** Why the whole cannot be a board; empty when it can. */
std::string fault_of(const Linked &link) {
    if (link.format != "kicad_pcb" && link.format != "step")
        return "is of a kind that HackCAD does not know";
    if (!is_size(link.width) || !is_size(link.height) || !is_size(link.thickness) || !fits(link.origin))
        return "has a size that cannot be";
    if (link.parts.size() > MOST_LINKED_PARTS)
        return "has more than " + std::to_string(MOST_LINKED_PARTS) + " parts";
    if (link.holes.size() > MOST_LINKED_HOLES)
        return "has more than " + std::to_string(MOST_LINKED_HOLES) + " mounting holes";
    if (link.tracks.size() + link.vias.size() > MOST_ON_BOARD)
        return "has more than " + std::to_string(MOST_ON_BOARD) + " traces and vias";
    std::set<std::string_view> ids;
    for (const auto &part : link.parts) {
        if (const auto fault = fault_of(part); !fault.empty())
            return "has the part " + part.name + ", which " + fault;
        if (!part.id.empty() && !ids.insert(part.id).second)
            return "has two parts with the same ID";
    }
    for (const auto &hole : link.holes) {
        if (!fits(hole.at) || !fits(hole.to) || !is_size(hole.diameter))
            return "has a hole with a place or a size that cannot be";
        if (!hole.id.empty() && !ids.insert(hole.id).second)
            return "has two holes with the same ID";
    }
    for (const auto &track : link.tracks)
        if (track.points.size() < 2 || track.points.size() > MOST_CORNERS || !is_size(track.width) || !std::ranges::all_of(track.points, [](Point2 point) { return fits(point); }))
            return "has a trace that cannot be";
    for (const auto &via : link.vias)
        if (!fits(via.at) || !is_size(via.drill) || !is_size(via.size))
            return "has a via that cannot be";
    return {};
}

std::size_t holes_of_pads(const Linked &link) {
    std::size_t holes = 0;
    for (const auto &part : link.parts)
        holes += std::size_t(std::ranges::count_if(part.pads, [](const LinkedPad &pad) { return pad.hole_width > 0; }));
    return holes;
}

} // namespace

BoardShape shape_of(const Linked &link) {
    BoardShape shape;
    shape.outer = link.outer.rim;
    for (const auto &cut : link.cut_outs)
        shape.cut_outs.push_back(cut.rim);
    shape.width = link.width;
    shape.height = link.height;
    return shape;
}

bool is_numbered(const std::string &name, char letter) {
    return name.size() > 1 && name.front() == letter && std::all_of(name.begin() + 1, name.end(), [](char c) { return c >= '0' && c <= '9'; });
}

std::string name_once(std::set<std::string> &taken, const std::string &name) {
    auto made = name;
    for (int i = 2; !taken.insert(made).second; ++i)
        made = name + " (" + std::to_string(i) + ")";
    return made;
}

void shorten(std::vector<LeftOut> &left_out) {
    if (left_out.size() <= MOST_LEFT_OUT)
        return;
    const int more = int(left_out.size() - MOST_LEFT_OUT);
    left_out.resize(MOST_LEFT_OUT);
    left_out.push_back({"more", "", std::nullopt, 0, more});
}

bool cuts_pads(const Linked &link) { return holes_of_pads(link) <= MOST_CUT; }

void move_by(Linked &link, Point2 by) {
    const artwork::Move move{.e = by.x, .f = by.y};
    const auto shift = [&](Point2 &point) { point = move.of(point); };
    const auto shift_rim = [&](LinkedRim &one) { one.rim = rim_of(artwork::moved(one.rim.line, move), std::move(one.rim.names)); };
    shift_rim(link.outer);
    std::ranges::for_each(link.cut_outs, shift_rim);
    for (auto &hole : link.holes) {
        shift(hole.at);
        shift(hole.to);
    }
    for (auto &part : link.parts)
        shift(part.at);
    for (auto &track : link.tracks)
        std::ranges::for_each(track.points, shift);
    for (auto &via : link.vias)
        shift(via.at);
    for (auto &one : link.left_out)
        if (one.at)
            shift(*one.at);
}

void name_uncut(Linked &link) {
    if (!link.vias.empty())
        link.left_out.insert(link.left_out.begin(), {"vias_not_cut", "", std::nullopt, 0, int(link.vias.size())});
    if (!cuts_pads(link))
        link.left_out.insert(link.left_out.begin(), {"holes_not_cut", "", std::nullopt, 0, int(holes_of_pads(link))});
}

void complete(Linked &link) {
    for (auto &part : link.parts) {
        library::Part made;
        made.id = "kicad";
        made.name = part.value.empty() ? part.footprint : part.value;
        made.bought = true;
        library::Electronic electronic;
        for (const auto &pad : part.pads) {
            if (!pad.number.empty() && std::ranges::none_of(electronic.pins, [&](const Pin &pin) { return pin.number == pad.number; }))
                electronic.pins.push_back({.number = pad.number, .name = pad.number, .role = ""});
            electronic.pads.push_back({.pin = pad.number, .at = pad.at, .width = pad.width, .height = pad.height, .shape = pad.shape, .hole_width = pad.hole_width, .hole_height = pad.hole_height});
        }
        for (const auto &hole : part.holes)
            electronic.holes.push_back(hole.bore);
        electronic.outline = part.outline;
        electronic.height = part.height;
        made.electronic = std::move(electronic);
        part.library = std::make_shared<const library::Part>(std::move(made));
    }
}

json::Value to_json(const Linked &link) {
    json::Object fields{
        {"file", {link.file}},
        {"path", {link.path}},
        {"format", {link.format}},
        {"hash", {link.hash}},
        {"saved", {link.saved}},
        {"major", {double(link.major)}},
        {"origin", point_json(link.origin)},
        {"width", {link.width}},
        {"height", {link.height}},
        {"thickness", {link.thickness}},
        {"copper", {double(link.copper)}},
        {"outer", rim_text(link.outer)},
        {"cut_outs", list_json(link.cut_outs, rim_text)},
        {"holes", list_json(link.holes,
                            [](const LinkedHole &one) {
                                return json::Value{json::Object{{"id", {one.id}}, {"key", {one.key}}, {"name", {one.name}}, {"at", point_json(one.at)}, {"to", point_json(one.to)}, {"diameter", {one.diameter}}}};
                            })},
        {"parts", list_json(link.parts, part_json)},
        {"tracks", list_json(link.tracks,
                             [](const LinkedTrack &one) {
                                 return json::Value{json::Object{{"net", {one.net}}, {"layer", {one.top ? "top" : "bottom"}}, {"width", {one.width}}, {"points", points_json(one.points)}}};
                             })},
        {"vias", list_json(link.vias,
                           [](const LinkedVia &one) {
                               return json::Value{json::Object{{"net", {one.net}}, {"at", point_json(one.at)}, {"drill", {one.drill}}, {"size", {one.size}}}};
                           })},
        {"left_out", list_json(link.left_out,
                               [](const LeftOut &one) {
                                   json::Object left{{"kind", {one.kind}}, {"name", {one.name}}, {"line", {double(one.line)}}, {"count", {double(one.count)}}};
                                   if (one.at)
                                       left.emplace("at", point_json(*one.at));
                                   return json::Value{std::move(left)};
                               })},
        {"changes", list_json(link.changes,
                              [](const LinkChange &one) {
                                  json::Object change{{"what", {one.what}}, {"how", {one.how}}, {"id", {one.id}}, {"name", {one.name}}};
                                  if (one.at)
                                      change.emplace("at", point_json(*one.at));
                                  return json::Value{std::move(change)};
                              })},
        {"gone", list_json(link.gone,
                           [](const Gone &one) {
                               return json::Value{json::Object{{"what", {one.what}}, {"id", {one.id}}, {"key", {one.key}}, {"name", {one.name}}, {"at", point_json(one.at)}}};
                           })},
        {"last", {double(link.last)}}};
    return joined(link.unknown, std::move(fields));
}

std::variant<Linked, Refusal> linked_of(const json::Value &value) {
    Linked link;
    link.file = text_of(value, "file");
    link.path = text_of(value, "path");
    link.format = text_of(value, "format");
    link.hash = text_of(value, "hash");
    link.saved = text_of(value, "saved");
    link.major = int(std::clamp(number_of(value, "major", 0), 0.0, 1000.0));
    link.origin = place_in(value, "origin");
    link.width = number_of(value, "width", 0);
    link.height = number_of(value, "height", 0);
    link.thickness = number_of(value, "thickness", 0);
    link.copper = int(std::clamp(number_of(value, "copper", 2), 0.0, 1000.0));
    const auto *outer = value.member("outer");
    auto rim = outer ? rim_in(*outer) : std::nullopt;
    bool whole = rim.has_value();
    if (rim)
        link.outer = std::move(*rim);
    each(value, "cut_outs", [&](const json::Value &one) {
        if (auto cut = rim_in(one))
            link.cut_outs.push_back(std::move(*cut));
        else
            whole = false;
    });
    if (!whole)
        return Refusal{"The linked board " + link.file + " has no outline that can be read."};
    each(value, "holes", [&](const json::Value &one) {
        LinkedHole hole{text_of(one, "id"), text_of(one, "key"), text_of(one, "name"), place_in(one, "at"), {}, number_of(one, "diameter", 0)};
        hole.to = point_in(one, "to").value_or(hole.at);
        link.holes.push_back(std::move(hole));
    });
    each(value, "parts", [&](const json::Value &one) { link.parts.push_back(part_in(one)); });
    each(value, "tracks", [&](const json::Value &one) {
        link.tracks.push_back({text_of(one, "net"), text_of(one, "layer") != "bottom", number_of(one, "width", 0), points_of(one.member("points"))});
    });
    each(value, "vias", [&](const json::Value &one) {
        link.vias.push_back({text_of(one, "net"), place_in(one, "at"), number_of(one, "drill", 0), number_of(one, "size", 0)});
    });
    each(value, "left_out", [&](const json::Value &one) {
        if (link.left_out.size() <= MOST_LEFT_OUT)
            link.left_out.push_back({text_of(one, "kind"), text_of(one, "name"), point_in(one, "at"), int(std::clamp(number_of(one, "line", 0), 0.0, 1e9)),
                                     int(std::clamp(number_of(one, "count", 1), 1.0, 1e9))});
    });
    each(value, "changes", [&](const json::Value &one) {
        link.changes.push_back({text_of(one, "what"), text_of(one, "how"), text_of(one, "id"), text_of(one, "name"), point_in(one, "at")});
    });
    each(value, "gone", [&](const json::Value &one) {
        link.gone.push_back({text_of(one, "what"), text_of(one, "id"), text_of(one, "key"), text_of(one, "name"), place_in(one, "at")});
    });
    link.last = std::uint64_t(std::clamp(number_of(value, "last", 0), 0.0, 9e15));
    link.unknown = others(value, {"file", "path", "format", "hash", "saved", "major", "origin", "width", "height", "thickness", "copper", "outer", "cut_outs", "holes", "parts",
                                  "tracks", "vias", "left_out", "changes", "gone", "last"});
    if (const auto fault = fault_of(link); !fault.empty())
        return Refusal{"The linked board " + link.file + " " + fault + "."};
    complete(link);
    return link;
}

} // namespace core::electronics
