/**
 * @file
 * The command `copy_linked_board` (R-ELEC-022): a board of our own from one that comes from KiCad, with its outline, holes, parts, nets,
 * traces and vias. Nothing ties the two together afterwards.
 */
#include "core/artwork/outlines.h"
#include "core/electronics/board.h"
#include "core/electronics/board_features.h"
#include "core/electronics/boards.h"
#include "core/electronics/linked.h"
#include "core/electronics/linked_change.h"
#include "core/electronics/join_nets.h"
#include "core/eval/key.h"
#include "core/json_fields.h"
#include "core/library/build.h"
#include "core/library/outline.h"
#include "core/project_commands.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;
using Outcome = std::variant<Applied, Refusal>;

constexpr double SAME = 1e-4; ///< In mm.
/** Into how many pieces a free curve of the outline is divided; the sketch has a smooth line through their ends. */
constexpr int CURVE_PIECES = 16;
/** How much copper stays around the hole of a pad that has none in the file, in mm. */
constexpr double LEAST_RING = 0.02;

double between(Point2 a, Point2 b) { return std::hypot(a.x - b.x, a.y - b.y); }

/** What the copy has in another way than the file, for the notices. */
struct Simpler {
    std::size_t pads = 0;
    std::vector<std::string> names;
};

// The outline

/** The radius of the corners when a closed line is an upright rectangle; nothing when it is another form. */
std::optional<double> rectangle_corner(const LinkedRim &outer, double width, double height) {
    const auto &line = outer.rim.line;
    std::size_t straight = 0, corners = 0;
    double radius = 0;
    for (const auto &piece : line) {
        const auto from = artwork::start_of(piece), to = artwork::end_of(piece);
        if (std::holds_alternative<kernel::Line>(piece)) {
            const bool upright = std::abs(from.x - to.x) < SAME && std::abs(std::abs(from.x) - width / 2) < SAME;
            const bool level = std::abs(from.y - to.y) < SAME && std::abs(std::abs(from.y) - height / 2) < SAME;
            if (!upright && !level)
                return std::nullopt;
            ++straight;
        } else if (const auto *arc = std::get_if<kernel::Arc>(&piece)) {
            const auto found = artwork::turn_of(*arc);
            if (!found)
                return std::nullopt;
            const auto &turn = *found;
            const Point2 middle{width / 2 - turn.radius, height / 2 - turn.radius};
            if (corners++ > 0 && std::abs(turn.radius - radius) > SAME)
                return std::nullopt;
            radius = turn.radius;
            if (std::abs(std::abs(turn.by) - std::numbers::pi / 2) > SAME || between({std::abs(turn.centre.x), std::abs(turn.centre.y)}, middle) > SAME)
                return std::nullopt;
        } else {
            return std::nullopt;
        }
    }
    if (straight != 4 || (corners != 0 && corners != 4))
        return std::nullopt;
    return radius;
}

void add_line(sketch::Sketch &drawing, Point2 from, Point2 to) { library::add_stroke(drawing, {.kind = sketch::Kind::line, .numbers = {from.x, from.y, to.x, to.y}}); }

void add_arc(sketch::Sketch &drawing, Point2 centre, double radius, double from, double by) {
    const double start = by < 0 ? from + by : from; // counter-clockwise
    library::add_stroke(drawing, {.kind = sketch::Kind::arc, .numbers = {centre.x, centre.y, radius, start, start + std::abs(by)}});
}

void add_rim(sketch::Sketch &drawing, const LinkedRim &rim) {
    for (const auto &piece : rim.rim.line) {
        if (std::holds_alternative<kernel::Line>(piece)) {
            add_line(drawing, artwork::start_of(piece), artwork::end_of(piece));
        } else if (const auto *arc = std::get_if<kernel::Arc>(&piece)) {
            if (const auto turn = artwork::turn_of(*arc))
                add_arc(drawing, turn->centre, turn->radius, turn->from, turn->by);
            else
                add_line(drawing, arc->from, arc->to);
        } else if (const auto *circle = std::get_if<kernel::Circle>(&piece)) {
            library::add_stroke(drawing, {.kind = sketch::Kind::circle, .numbers = {circle->centre.x, circle->centre.y, circle->radius}});
        } else {
            library::Stroke stroke{.kind = sketch::Kind::spline, .numbers = {}};
            for (int i = 0; i <= CURVE_PIECES; ++i) {
                const auto at = i == 0 ? artwork::start_of(piece) : i == CURVE_PIECES ? artwork::end_of(piece) : artwork::point_on(piece, double(i) / CURVE_PIECES);
                stroke.through.push_back({at.x, at.y});
            }
            library::add_stroke(drawing, stroke);
        }
    }
}

bool is_slot(const LinkedHole &hole) { return between(hole.at, hole.to) > SAME; }

void add_slot(sketch::Sketch &drawing, const LinkedHole &hole) {
    const double length = between(hole.at, hole.to), r = hole.diameter / 2;
    const Point2 side{-(hole.to.y - hole.at.y) / length * r, (hole.to.x - hole.at.x) / length * r};
    const double up = std::atan2(side.y, side.x);
    add_line(drawing, {hole.at.x - side.x, hole.at.y - side.y}, {hole.to.x - side.x, hole.to.y - side.y});
    add_arc(drawing, hole.to, r, up - std::numbers::pi, std::numbers::pi);
    add_line(drawing, {hole.to.x + side.x, hole.to.y + side.y}, {hole.at.x + side.x, hole.at.y + side.y});
    add_arc(drawing, hole.at, r, up, std::numbers::pi);
}

/** The sketch with the outline, its cut-outs and its slots; nothing when a rectangle says it all. */
std::optional<sketch::Sketch> sketch_for(const Linked &link, double &corner) {
    const auto round = rectangle_corner(link.outer, link.width, link.height);
    if (round && link.cut_outs.empty() && std::ranges::none_of(link.holes, is_slot)) {
        corner = *round;
        return std::nullopt;
    }
    sketch::Sketch drawing;
    add_rim(drawing, link.outer);
    for (const auto &one : link.cut_outs)
        add_rim(drawing, one);
    for (const auto &hole : link.holes)
        if (is_slot(hole))
            add_slot(drawing, hole);
    return drawing;
}

// The parts

json::Value pair(double x, double y) { return {json::Array{{x}, {y}}}; }

/** The numbers of the pins that the pads of a part are, in their order: that of the file, or one of ours where it has none that can be used. */
std::vector<std::string> pins_of_pads(const LinkedPart &part) {
    std::set<std::string> taken;
    for (const auto &pad : part.pads)
        taken.insert(pad.number);
    std::vector<std::string> pins;
    std::map<std::string, std::string> ours;
    int last = 0;
    for (const auto &pad : part.pads) {
        if (!pin_problem(pad.number)) {
            pins.push_back(pad.number);
            continue;
        }
        auto &name = pad.number.empty() ? pins.emplace_back() : ours[pad.number];
        while (name.empty())
            if (auto next = "X" + std::to_string(++last); taken.insert(next).second)
                name = std::move(next);
        if (!pad.number.empty())
            pins.push_back(name);
    }
    return pins;
}

json::Value pad_json(const LinkedPad &pad, const std::string &pin, Simpler &simpler) {
    double width = pad.width, height = pad.height;
    const double turn = std::remainder(pad.turn, 180);
    const bool across = std::abs(std::abs(turn) - 90) < 45;
    if (across)
        std::swap(width, height);
    bool other = std::abs(turn) > 0.1 && std::abs(std::abs(turn) - 90) > 0.1;
    if (pad.shape == "round" && !(width == height))
        width = height = std::max(width, height);
    const bool drilled = pad.hole_width > 0;
    if (drilled) { // the legs must fit, so the copper goes where the hole is
        other = other || between(pad.at, pad.hole_at) > 0.01;
        const double least_x = pad.hole_width + LEAST_RING, least_y = pad.hole_height + LEAST_RING;
        other = other || width < least_x || height < least_y;
        width = std::max(width, pad.shape == "round" ? std::max(least_x, least_y) : least_x);
        height = pad.shape == "round" ? width : std::max(height, least_y);
    }
    simpler.pads += other;
    const auto at = drilled ? pad.hole_at : pad.at;
    json::Object fields{{"pin", {pin}}, {"at", pair(at.x, at.y)}, {"size", pair(width, height)}, {"shape", {pad.shape}}};
    if (drilled)
        fields.emplace("hole", pair(pad.hole_width, pad.hole_height));
    return {std::move(fields)};
}

/** A block as high as the part, as the steps of a library part. */
json::Value block_json(const LinkedPart &part) {
    double low_x = 1e9, high_x = -1e9, low_y = 1e9, high_y = -1e9;
    for (const auto &point : part.outline) {
        low_x = std::min(low_x, point.x);
        high_x = std::max(high_x, point.x);
        low_y = std::min(low_y, point.y);
        high_y = std::max(high_y, point.y);
    }
    sketch::Sketch drawing;
    const Point2 corners[] = {{low_x, low_y}, {high_x, low_y}, {high_x, high_y}, {low_x, high_y}};
    for (std::size_t i = 0; i < 4; ++i)
        add_line(drawing, corners[i], corners[(i + 1) % 4]);
    auto lines = sketch::to_json(drawing);
    lines.insert_or_assign("attachment", json::Value{json::Object{{"plane", {"top"}}, {"offset", {0.0}}}});
    json::Array steps{{json::Object{{"id", {"sketch-1"}}, {"type", {"sketch"}}, {"name", {"Sketch 1"}}, {"params", {std::move(lines)}}}},
                      {json::Object{{"id", {"extrude-1"}},
                                    {"type", {"extrude"}},
                                    {"name", {"Extrude 1"}},
                                    {"params", {json::Object{{"sketch", {"sketch-1"}}, {"distance", {part.height}}, {"regions", {json::Array{{"line-1+line-2+line-3+line-4"}}}}}}}}}};
    return {json::Object{{"id", {"part-1"}}, {"name", {"part"}}, {"features", {std::move(steps)}}}};
}

/** The prefix of a designator when it is one that we can use: `U` of `U3`. */
std::optional<std::string> prefix_of(const std::string &name) {
    const auto digits = name.find_last_not_of("0123456789");
    if (digits == std::string::npos || digits + 1 == name.size() || name[digits + 1] == '0')
        return std::nullopt;
    auto prefix = name.substr(0, digits + 1);
    return prefix_problem(prefix) ? std::nullopt : std::optional(std::move(prefix));
}

/** The letters that a name begins with, for a new number; `U` when it has none. */
std::string letters_of(const std::string &name) {
    std::string letters;
    for (const char c : name)
        if ((c >= 'A' && c <= 'Z') && letters.size() < 8)
            letters += c;
        else
            break;
    return letters.empty() || prefix_problem(letters) ? "U" : letters;
}

/** A part of the library like this one, kept in the project; parts that are equal share it. */
std::variant<library::Part, Refusal> library_part(Model &model, const LinkedPart &part, const std::string &prefix, const std::vector<std::string> &pins, Simpler &simpler) {
    json::Array pads, numbers, holes, outline;
    std::set<std::string> listed;
    for (std::size_t i = 0; i < pins.size(); ++i) {
        pads.push_back(pad_json(part.pads[i], pins[i], simpler));
        if (listed.insert(pins[i]).second)
            numbers.push_back({json::Object{{"number", {pins[i]}}}});
    }
    for (const auto &hole : part.holes)
        holes.push_back({json::Object{{"at", pair(hole.bore.at.x, hole.bore.at.y)}, {"size", {hole.bore.size}}}});
    for (const auto &point : part.outline)
        outline.push_back(pair(point.x, point.y));
    json::Object electronic{{"prefix", {prefix}}, {"pins", {std::move(numbers)}}, {"pads", {std::move(pads)}}, {"outline", {std::move(outline)}}, {"height", {part.height}}};
    if (!holes.empty())
        electronic.emplace("holes", json::Value{std::move(holes)});
    if (pins.empty())
        electronic.emplace("bare", json::Value{true});
    const auto colon = part.footprint.rfind(':');
    std::variant<library::Part, Refusal> read = Refusal{};
    for (const auto &name : {colon == std::string::npos ? part.footprint : part.footprint.substr(colon + 1), std::string("Part from KiCad")}) {
        if (name.empty())
            continue;
        json::Object file{{"format", {1.0}},
                          {"id", {""}},
                          {"version", {"1.0.0"}},
                          {"name", {name}},
                          {"shelf", {"components"}},
                          {"part", block_json(part)},
                          {"metadata", {json::Object{{"bought", {true}}, {"bom", {name}}}}},
                          {"connectors", {json::Array{{json::Object{{"name", {"seat"}}, {"kind", {"seat"}}, {"at", {json::Array{{0.0}, {0.0}, {0.0}}}}, {"direction", {json::Array{{0.0}, {0.0}, {1.0}}}}}}}}},
                          {"electronic", {electronic}}};
        file.insert_or_assign("id", json::Value{"kicad-" + eval::text_of(eval::sha256(json::write({file}))).substr(0, 32)});
        read = library::read_part(json::write({std::move(file)}), library::Origin::project);
        if (const auto *made = std::get_if<library::Part>(&read)) { // a name can be one that no library part may have, such as a link
            if (!model.library.contains(made->id))
                library::keep(model, *made);
            return read;
        }
    }
    return Refusal{"The part " + part.name + " cannot be copied: " + std::get<Refusal>(read).reason};
}

/** Makes the parts parts of the circuit and puts them on the board; says which pins each net has. */
std::optional<Refusal> copy_parts(Model &model, Layout &layout, Netlist &netlist, const Linked &link, core::Part &body, std::map<std::string, std::vector<std::string>> &wired, Simpler &simpler) {
    std::set<std::string> steps, used;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            steps.insert(feature->name);
    for (const auto &part : netlist.parts)
        used.insert(part.designator);
    for (const auto &part : link.parts)
        used.insert(part.name); // a new number is none that another part of the board has
    std::set<std::string> taken;
    for (const auto &part : netlist.parts)
        taken.insert(part.designator);
    for (const auto &other : model.layouts)
        for (const auto &jumper : other->board.jumpers) {
            taken.insert(jumper.id);
            used.insert(jumper.id);
        }
    std::map<std::string, int> last;
    for (const auto &part : link.parts) {
        const auto own = prefix_of(part.name);
        const auto prefix = own.value_or(letters_of(part.name));
        auto designator = part.name;
        if (!own || taken.contains(designator)) {
            do
                designator = prefix + std::to_string(++last[prefix]);
            while (!used.insert(designator).second);
            simpler.names.push_back(part.name + " is " + designator);
        }
        taken.insert(designator);
        const auto pins = pins_of_pads(part);
        const auto made = library_part(model, part, prefix, pins, simpler);
        if (const auto *refused = std::get_if<Refusal>(&made))
            return *refused;
        const auto &library = std::get<library::Part>(made);
        netlist.parts.push_back({.designator = designator,
                                 .prefix = prefix,
                                 .library = library.id,
                                 .value = part.value.size() > LONGEST_NAME ? "" : part.value,
                                 .pins = library.electronic->pins,
                                 .ratings = library.electronic->ratings,
                                 .unknown = {}});
        std::set<std::string> joined;
        for (std::size_t i = 0; i < pins.size(); ++i)
            if (!part.pads[i].net.empty() && joined.insert(pins[i]).second)
                wired[part.pads[i].net].push_back(designator + "." + pins[i]);
        Placement placement;
        placement.part = designator;
        placement.rotation = part.rotation;
        placement.spot = Spot{.at = part.at, .top = part.top, .height = {}};
        layout.placements.push_back(std::move(placement));
        body.features.push_back(std::make_shared<const Feature>(Feature{"board_component-" + project_commands::next_number(model, "board_component"), "board_component",
                                                                        name_once(steps, designator + " " + library.name), json::Object{{"layout", {layout.id}}, {"part", {designator}}}}));
    }
    return std::nullopt;
}

/** A name of a net that the netlist has room for: `SDA`, then `SDA 2`. */
std::string net_name(std::set<std::string> &taken, const std::string &wish) {
    const auto base = wish.size() + 6 > LONGEST_NAME ? std::string("Net from KiCad") : wish;
    auto name = base;
    for (int number = 2; !taken.insert(name).second; ++number)
        name = base + " " + std::to_string(number);
    return name;
}

/** Makes the nets, and says which ID each name of the file became. */
std::map<std::string, std::string> copy_nets(Model &model, Netlist &netlist, const Linked &link, const std::map<std::string, std::vector<std::string>> &wired) {
    std::set<std::string> all, taken, drawn;
    for (const auto &track : link.tracks)
        drawn.insert(track.net);
    for (const auto &via : link.vias)
        drawn.insert(via.net);
    all = drawn;
    for (const auto &[name, pins] : wired)
        all.insert(name);
    for (const auto &net : netlist.nets)
        taken.insert(net.name);
    std::map<std::string, std::string> ids{{"", ""}};
    for (const auto &name : all) {
        const auto pins = wired.find(name);
        // KiCad gives each pin that is on nothing a net of its own.
        if (name.empty() || (name.starts_with("unconnected-(") && !drawn.contains(name)))
            continue;
        const auto plain = name.substr(name.rfind('/') == std::string::npos ? 0 : name.rfind('/') + 1);
        Net net{.id = "net-" + project_commands::next_number(model, "net"), .name = net_name(taken, name), .role = plain == "GND" ? "ground" : "signal", .pins = {}, .unknown = {}};
        if (pins != wired.end())
            net.pins = pins->second;
        ids.emplace(name, net.id);
        netlist.nets.push_back(std::move(net));
    }
    return ids;
}

void copy_copper(Model &model, Board &board, const Linked &link, const std::map<std::string, std::string> &nets) {
    for (const auto &one : link.tracks) {
        auto id = "trace-" + project_commands::next_number(model, "trace");
        board.traces.push_back({.id = std::move(id), .net = nets.at(one.net), .top = one.top, .width = one.width, .points = one.points});
    }
    for (const auto &one : link.vias) {
        auto id = "via-" + project_commands::next_number(model, "via");
        board.vias.push_back({.id = std::move(id), .net = nets.at(one.net), .at = one.at, .drill = one.drill, .size = one.size});
    }
    for (const auto &one : link.holes)
        if (!is_slot(one)) {
            auto id = "drill-" + project_commands::next_number(model, "drill");
            board.holes.push_back({.id = std::move(id), .at = one.at, .diameter = one.diameter});
        }
}

std::vector<std::string> notices_of(const Simpler &simpler) {
    std::vector<std::string> notices;
    if (!simpler.names.empty()) {
        std::string list;
        for (std::size_t i = 0; i < std::min<std::size_t>(simpler.names.size(), 5); ++i)
            list += (i ? ", " : "") + simpler.names[i];
        if (simpler.names.size() > 5)
            list += " and " + std::to_string(simpler.names.size() - 5) + " more";
        notices.push_back("Some parts have another name in the copy: " + list + ".");
    }
    if (simpler.pads > 0)
        notices.push_back(std::to_string(simpler.pads) + (simpler.pads == 1 ? " pad is" : " pads are") + " simpler in the copy: it is upright, with its hole in the middle. Check the distances.");
    return notices;
}

} // namespace

std::string copy_refused(const Linked &link) {
    if (link.copper > 2)
        return "too_many_layers: This board has " + std::to_string(link.copper) + " copper layers. HackCAD boards have one or two.";
    for (const auto &one : link.left_out)
        if (one.kind == "tracks_many")
            return "This board has more traces than a board of HackCAD can have, so it cannot be copied.";
    return {};
}

// trace: R-ELEC-022.C1, C2, C3, C4
Outcome copy_linked_board(const Model &before, const json::Value &args) {
    const auto id = json_fields::text_of(args, "layout");
    const auto place = project_commands::place(before.layouts, id);
    if (place == before.layouts.size())
        return project_commands::unknown("layout", id);
    if (!before.layouts[place]->board.link)
        return Refusal{"This board does not come from KiCad: it can be changed as it is."};
    auto link = *before.layouts[place]->board.link;
    if (auto why = copy_refused(link); !why.empty())
        return Refusal{std::move(why)};
    if (before.layouts.size() >= MOST_LAYOUTS)
        return Refusal{"A project has " + std::to_string(MOST_LAYOUTS) + " layouts at most."};
    const auto middle = artwork::box_of(link.outer.rim.line).middle();
    move_by(link, {-middle.x, -middle.y});

    Applied result{before, ""};
    auto &model = result.model;
    auto kept = netlist_to_change(model);
    Layout layout;
    layout.type = "milled";
    layout.id = "layout-" + project_commands::next_number(model, "layout");
    layout.netlist = kept.id;
    layout.width = link.width;
    layout.height = link.height;
    layout.board.thickness = link.thickness;
    const bool above = std::ranges::any_of(link.tracks, &LinkedTrack::top) || !link.vias.empty();
    layout.board.copper = link.copper == 1 && !above ? 1 : 2;

    std::string wish = "Board";
    for (const auto &part : before.parts)
        if (std::ranges::any_of(part->features, [&](const auto &one) { return belongs(*one, "board", id); }))
            wish = part->name;
    result.name = project_commands::PartNames(model).take(wish + " (copy)");
    core::Part body{"part-" + project_commands::next_number(model, "part"), result.name, {}};
    if (const auto drawing = sketch_for(link, layout.board.corner)) {
        const auto number = project_commands::next_number(model, "sketch");
        auto params = sketch::to_json(*drawing);
        params.insert_or_assign("attachment", json::Value{json::Object{{"plane", {"top"}}, {"offset", {0.0}}}});
        layout.board.outline = "sketch-" + number;
        body.features.push_back(std::make_shared<const Feature>(Feature{layout.board.outline, "sketch", project_commands::free_name(model, "Board outline"), std::move(params)}));
    }
    body.features.push_back(std::make_shared<const Feature>(
        Feature{"board-" + project_commands::next_number(model, "board"), "board", project_commands::free_name(model, "Board"), json::Object{{"layout", {layout.id}}}}));

    Simpler simpler;
    std::map<std::string, std::vector<std::string>> wired;
    if (auto refused = copy_parts(model, layout, kept, link, body, wired, simpler))
        return *refused;
    copy_copper(model, layout.board, link, copy_nets(model, kept, link, wired));
    if (auto refused = check(kept))
        return Refusal{"The board cannot be copied: " + refused->reason};
    model.parts.push_back(std::make_shared<const core::Part>(std::move(body)));
    const auto shape = shape_of(model, layout);
    if (const auto *refused = std::get_if<Refusal>(&shape))
        return *refused;
    model.layouts.push_back(std::make_shared<const Layout>(std::move(layout)));
    result.notices = notices_of(simpler);
    return keep_netlist(std::move(result), std::move(kept));
}

} // namespace core::electronics
