// The recipes of the shelves Motion and Profiles (R-LIB-014): profiles, rails, screws, motors, wheels and what belongs to them.
// Where the sizes come from stands in the `source` of each part.
#include "recipes_electronic_parts.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace recipes {
namespace {

// --- The shelves Motion and Profiles (R-LIB-014).

/** What a part that is sawn to length says of its length: 10 to 3000 mm (C1). */
Object length_limits() {
    return {{"length", Value{Object{{"label", text("Length")}, {"smallest", text("10 mm")}, {"largest", text("3000 mm")}}}}};
}

/** What a part says of the depth of its holes. */
const Value HOLE_DEPTH{Object{{"label", text("Depth of the screw holes in the host")}}};

std::string lower(std::string name) {
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return name;
}

/** A cylinder of the footprint about a place, in mm. */
Value cut_at(Place middle, const std::string &diameter, const std::string &depth) {
    auto one = cut(diameter, depth);
    std::get<Object>(one.content)["x"] = text(with_unit(middle[0], false));
    std::get<Object>(one.content)["y"] = text(with_unit(middle[1], false));
    return one;
}

/** The four corners of a rectangle about the origin, such as those of a motor's screws. */
std::vector<Place> corners(double width, double length) {
    return {{width / 2, length / 2}, {-width / 2, length / 2}, {-width / 2, -length / 2}, {width / 2, -length / 2}};
}

/** Holes for screws from below: in the part, a connector each and cuts through the host. */
void screw_holes(Drawing &drawing, Facts &facts, const std::vector<Place> &places, const std::string &hole, const std::string &deep,
                 const std::string &through) {
    if (facts.connectors.empty())
        facts.connectors = axis_and_seat();
    for (std::size_t i = 0; i < places.size(); ++i) {
        drawing.disc_at(places[i], hole, deep, {.operation = "cut"});
        facts.footprint.push_back(cut_at(places[i], through, "depth"));
        facts.connectors.push_back(
            connector("hole " + std::to_string(i + 1), "axis", {Value{places[i][0]}, Value{places[i][1]}, Value{0.0}}, {0, 0, -1}));
    }
}

/**
 * V-slot and C-beam: cells of 20 mm, each open side with a slot, standing on its end. The section is that of bd-vslot (MIT
 * licence, commit 607d49e852) without its rounded corners and the notch in the floor of the slots.
 */
class Profile {
  public:
    explicit Profile(std::vector<std::string> rows) : rows_(std::move(rows)) {}

    /** The outside, slots and all, once around. */
    std::vector<Place> outside() const {
        // From cell to cell with the profile at the left: a side is a cell and the way out of it.
        std::vector<Place> found;
        int x = 0, y = 0;
        while (!filled(x, y))
            ++x;
        const int first = x;
        std::array<int, 2> out{0, -1};
        do {
            const Place middle = middle_of(x, y), across{static_cast<double>(-out[1]), static_cast<double>(out[0])};
            const auto add = [&](double along, double away) {
                found.push_back({middle[0] + across[0] * along + out[0] * away, middle[1] + across[1] * along + out[1] * away});
            };
            for (const auto &[along, away] : SLOT)
                add(-along, away);
            for (auto one = SLOT.rbegin(); one != SLOT.rend(); ++one)
                add((*one)[0], (*one)[1]);
            // On to the next side: around the corner, straight on, or into the inner corner.
            const std::array<int, 2> on{-out[1], out[0]};
            if (!filled(x + on[0], y + on[1])) {
                add(10, 10);
                out = on;
            } else if (filled(x + on[0] + out[0], y + on[1] + out[1])) {
                add(10, 10);
                x += on[0] + out[0], y += on[1] + out[1];
                out = {-on[0], -on[1]};
            } else
                x += on[0], y += on[1];
        } while (x != first || y != 0 || out != std::array<int, 2>{0, -1});
        return found;
    }

    /** The hollows between the cells. */
    std::vector<std::vector<Place>> hollows() const {
        std::vector<std::vector<Place>> found;
        for (int y = 0; y < static_cast<int>(rows_.size()); ++y)
            for (int x = 0; x < static_cast<int>(rows_.front().size()); ++x)
                for (const std::array<int, 2> to : {std::array<int, 2>{1, 0}, std::array<int, 2>{0, 1}})
                    if (filled(x, y) && filled(x + to[0], y + to[1]))
                        found.push_back(hollow(x, y, to));
        return found;
    }

    /** The middle of each cell, where the bore is. */
    std::vector<Place> bores() const {
        std::vector<Place> found;
        for (int y = 0; y < static_cast<int>(rows_.size()); ++y)
            for (int x = 0; x < static_cast<int>(rows_.front().size()); ++x)
                if (filled(x, y))
                    found.push_back(middle_of(x, y));
        return found;
    }

    /** The mouth of each slot, on the outside, and the way into the profile. */
    std::vector<std::pair<Place, Place>> slots() const {
        std::vector<std::pair<Place, Place>> found;
        for (int y = 0; y < static_cast<int>(rows_.size()); ++y)
            for (int x = 0; x < static_cast<int>(rows_.front().size()); ++x)
                for (const std::array<int, 2> out : {std::array<int, 2>{1, 0}, std::array<int, 2>{0, 1}, std::array<int, 2>{-1, 0}, std::array<int, 2>{0, -1}})
                    if (filled(x, y) && !filled(x + out[0], y + out[1])) {
                        const auto middle = middle_of(x, y);
                        found.push_back({{middle[0] + 10 * out[0], middle[1] + 10 * out[1]}, {0.0 - out[0], 0.0 - out[1]}});
                    }
        return found;
    }

  private:
    /** Half of an open slot, from its mouth to its floor: along the side from the middle, and out from the middle of the cell. */
    static constexpr std::array<Place, 6> SLOT{{{4.58, 10}, {3.125, 8.545}, {3.125, 8.2}, {5.5, 8.2}, {5.5, 6.56}, {2.84, 3.9}}};

    bool filled(int x, int y) const {
        return y >= 0 && y < static_cast<int>(rows_.size()) && x >= 0 && x < static_cast<int>(rows_.front().size()) &&
               rows_[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] == '#';
    }
    Place middle_of(int x, int y) const {
        return {20.0 * x + 10 - 10.0 * static_cast<double>(rows_.front().size()), 20.0 * y + 10 - 10.0 * static_cast<double>(rows_.size())};
    }
    std::vector<Place> hollow(int x, int y, std::array<int, 2> to) const {
        const std::array<int, 2> side{-to[1], to[0]};
        const auto middle = middle_of(x, y);
        std::vector<Place> found;
        const auto add = [&](double along, double across) {
            found.push_back({middle[0] + to[0] * along + side[0] * across, middle[1] + to[1] * along + side[1] * across});
        };
        // One side of the line between the cells after the other: outside there, or the inner corner of a C-beam.
        const auto half = [&](int which) {
            const bool inner = filled(x + which * side[0], y + which * side[1]) || filled(x + to[0] + which * side[0], y + to[1] + which * side[1]);
            const std::vector<Place> corner = inner ? std::vector<Place>{{3.9, 2.84}, {9.26, 8.2}} : std::vector<Place>{{3.9, 3.16}, {7.3, 6.56}, {7.3, 8.2}};
            std::vector<Place> both = corner;
            for (auto one = corner.rbegin(); one != corner.rend(); ++one)
                both.push_back({20 - (*one)[0], (*one)[1]});
            if (which < 0)
                std::reverse(both.begin(), both.end());
            for (const auto &[along, across] : both)
                add(along, which * across);
        };
        half(1);
        half(-1);
        return found;
    }

    std::vector<std::string> rows_; ///< `#` for a cell, along x; the first row is the one at the smallest y.
};

File profile(const std::string &id, const std::string &name, const std::string &size, const Profile &section, std::vector<std::string> tags) {
    Drawing drawing("rail");
    drawing.setting("length", "500 mm", true);
    drawing.setting("depth", "10 mm", true);
    drawing.outline(section.outside(), "length");
    for (const auto &hollow : section.hollows())
        drawing.outline(hollow, "length", {.operation = "cut"});
    Facts facts{.id = id,
                .name = name,
                .shelf = "profiles",
                .source = "Section: the published drawing bd-vslot of the OpenBuilds profiles, compared with the drawing openscad-openbuilds; corners "
                          "drawn sharp. Makers differ by some tenths of a millimetre: measure yours before a close fit",
                .standard = {},
                .bom = name,
                .tags = std::move(tags),
                .exposed = {"length", "depth"},
                .rows = {{size, {{"length", "500 mm"}}}},
                .footprint = {},
                .mode = "part",
                .connectors = axis_and_seat(),
                .process = "cut",
                .settings = length_limits()};
    facts.settings["depth"] = HOLE_DEPTH;
    facts.tags.insert(facts.tags.end(), {"extrusion", "aluminium", "aluminum", "rail", "v-slot", "openbuilds"});
    facts.connectors.push_back(connector("far end", "seat", {Value{0.0}, Value{0.0}, text("length")}, {0, 0, -1}));
    const auto bores = section.bores();
    for (std::size_t i = 0; i < bores.size(); ++i) {
        drawing.disc_at(bores[i], "4.2 mm", "length", {.operation = "cut"});
        facts.footprint.push_back(cut_at(bores[i], "5.5 mm", "depth"));
        facts.connectors.push_back(connector("bore " + std::to_string(i + 1), "axis", {Value{bores[i][0]}, Value{bores[i][1]}, Value{0.0}}, {0, 0, -1}));
    }
    const auto slots = section.slots();
    for (std::size_t i = 0; i < slots.size(); ++i) {
        const auto &[mouth, in] = slots[i];
        facts.connectors.push_back(connector("slot " + std::to_string(i + 1), "seat", {Value{mouth[0]}, Value{mouth[1]}, text("length / 2")}, {in[0], in[1], 0}));
    }
    return file(facts, drawing);
}

/** A round bar sawn to length, standing on its end: a TR8 lead screw, drawn without its thread, or a smooth rod. */
File bar(bool screw) {
    Drawing drawing(screw ? "leadscrew" : "rod");
    drawing.setting("d", "8 mm");
    if (screw)
        drawing.setting("lead", "8 mm");
    drawing.setting("length", "300 mm", true);
    drawing.disc("d", "length");
    Facts facts{.id = screw ? "lead-screw-tr8" : "smooth-rod-8",
                .name = screw ? "Lead screw TR8" : "Smooth rod 8 mm",
                .shelf = "motion",
                .source = screw ? "Nominal: trapezoidal thread Tr8, 8 mm outside, pitch 2 mm, with 1, 2 or 4 starts. The thread is not drawn"
                                : "Nominal: 8 mm hardened rod, tolerance h6, for LM8UU bearings",
                .standard = screw ? "ISO 2904 (trapezoidal thread)" : "",
                .bom = screw ? "Lead screw TR8" : "Smooth rod 8 mm",
                .tags = screw ? std::vector<std::string>{"leadscrew", "acme", "t8", "trapezoidal", "z axis", "metric"}
                              : std::vector<std::string>{"rod", "shaft", "linear rod", "guide", "metric"},
                .exposed = {"length"},
                .rows = {},
                .footprint = {},
                .connectors = axis_and_seat(),
                .process = "cut",
                .settings = length_limits()};
    facts.connectors.push_back(connector("far end", "seat", {Value{0.0}, Value{0.0}, text("length")}, {0, 0, -1}));
    if (screw)
        for (const char *lead : {"2", "4", "8"})
            facts.rows.push_back({std::string("TR8 × ") + lead, {{"lead", std::string(lead) + " mm"}}});
    else
        facts.rows.push_back({"8 mm", {{"d", "8 mm"}}});
    return file(facts, drawing);
}

/** What the nuts of TR8 screws have in common: a size for each lead, and the depth of their holes in the host. */
Facts nut_facts(const std::string &id, const std::string &name, const std::string &source) {
    Facts facts{.id = id,
                .name = name,
                .shelf = "motion",
                .source = source,
                .standard = {},
                .bom = name,
                .tags = {"nut", "leadscrew", "lead screw", "acme", "t8", "metric"},
                .exposed = {"depth"},
                .rows = {},
                .footprint = {},
                .connectors = axis_and_seat()};
    for (const char *lead : {"2", "4", "8"})
        facts.rows.push_back({std::string("TR8 × ") + lead, {{"lead", std::string(lead) + " mm"}}});
    return facts;
}

/** The brass flange nut of a TR8 screw: the flange on the host, the long end in it. */
File flange_nut() {
    Drawing drawing("leadnut");
    drawing.setting("lead", "8 mm");
    drawing.setting("depth", "10 mm", true);
    drawing.disc("22 mm", "3.5 mm");
    drawing.disc("10.2 mm", "5 mm", {.operation = "join"});
    drawing.disc("10.2 mm", "10 mm", {.operation = "join", .reverse = true});
    drawing.disc("8 mm", "20 mm", {.operation = "cut", .offset = "-12 mm"});
    auto facts = nut_facts("lead-nut-tr8", "Lead screw nut TR8, flanged",
                           "Typical brass nut of 3D printers: flange 22 mm, body 10.2 mm, four holes on a 16 mm circle, checked against the drawing "
                           "library NopSCADlib; not one maker's datasheet. Nuts of other makers have three holes on 19 mm");
    facts.footprint.push_back(fitted(cut("10.2 mm", "depth"), "clearance"));
    screw_holes(drawing, facts, {{8, 0}, {0, 8}, {-8, 0}, {0, -8}}, "3.5 mm", "3.5 mm", "3.4 mm");
    return file(facts, drawing);
}

/** The OpenBuilds nut block: the face with the screws on the host, the lead screw 6 mm above it along y. */
File nut_block() {
    Drawing drawing("nutblock");
    drawing.setting("lead", "8 mm");
    drawing.setting("depth", "10 mm", true);
    drawing.block_at(0, -6.5, 34, 33, 12);
    drawing.disc_at({0, 6}, "8 mm", "40 mm", {.operation = "cut", .offset = "-15 mm", .plane = "front"});
    drawing.block_at(-4, -12.5, 31, 5, 12, {.operation = "cut"});
    auto facts = nut_facts("anti-backlash-nut-block-tr8", "Anti-backlash nut block TR8",
                           "OpenBuilds anti-backlash nut block for the 8 mm screw (hole spacing 20 mm, maker's page); 34 × 33 × 12 mm and the slot from the "
                           "drawing openscad-openbuilds. That the blocks for the leads 2 and 4 mm are the same is an estimate");
    facts.tags.insert(facts.tags.end(), {"backlash", "openbuilds"});
    screw_holes(drawing, facts, {{10, 0}, {-10, 0}}, "5 mm", "12 mm", "5.5 mm");
    facts.connectors.push_back(connector("lead screw", "axis", {Value{0.0}, Value{0.0}, Value{6.0}}, {0, 1, 0}));
    return file(facts, drawing);
}

/** The sizes of an MGN rail and of a carriage on it, in mm. */
struct Mgn {
    std::string name;
    double width, height, sink, pitch, margin; ///< Of the rail: how deep the screw heads go, from hole to hole, from the end to the first.
    double carriage_width, carriage_height, gap; ///< Of the carriage: its height above the rail's foot, and the air under it.
};
const Mgn MGN9{"MGN9", 9, 6.5, 3.5, 20, 7.5, 20, 10, 2}, MGN12{"MGN12", 12, 8, 4.5, 25, 10, 27, 13, 3};
const std::string MGN_SOURCE = "Usual sizes of MGN rails, which HIWIN and others make alike, checked against the drawing library NopSCADlib; "
                               "not read from one maker's datasheet. Rail and carriage are drawn without their ball grooves";

/** An MGN rail, lying along x on its host, the first of its holes at the origin: as many holes as go on its length. */
File linear_rail(const Mgn &mgn) {
    Drawing drawing("rail");
    drawing.setting("length", "300 mm", true);
    drawing.setting("depth", "10 mm", true);
    drawing.setting("pitch", with_unit(mgn.pitch, false));
    drawing.setting("margin", with_unit(mgn.margin, false));
    drawing.setting("n", "1");
    drawing.setting("first", "(length - (n - 1) * pitch) / 2");
    drawing.outline({{-mgn.width / 2, 0}, {mgn.width / 2, 0}, {mgn.width / 2, mgn.height}, {-mgn.width / 2, mgn.height}}, "length",
                    {.offset = "0 mm - first", .plane = "right"});
    const auto top = with_unit(mgn.height, false);
    drawing.disc("3.5 mm", top, {.operation = "cut"});
    drawing.disc("6 mm", with_unit(mgn.sink, false), {.operation = "cut", .offset = with_unit(mgn.height - mgn.sink, false)});
    drawing.repeat(2, "n", "pitch");
    auto screw = cut("3.4 mm", "depth");
    std::get<Object>(screw.content)["count"] = text("n");
    std::get<Object>(screw.content)["stepX"] = text("pitch");
    Facts facts{.id = "linear-rail-" + lower(mgn.name),
                .name = "Linear rail " + mgn.name,
                .shelf = "motion",
                .source = MGN_SOURCE,
                .standard = {},
                .bom = "Linear rail " + mgn.name,
                .tags = {"linear rail", "linear guide", "guide", mgn.name + "C", mgn.name + "H", "metric"},
                .exposed = {"length", "depth"},
                .rows = {{mgn.name, {{"length", "300 mm"}}}},
                .footprint = {screw},
                .connectors = axis_and_seat(),
                .process = "cut",
                .settings = length_limits(),
                .counts = {{"n", Value{Object{{"along", text("length - 2 * margin")}, {"every", text("pitch")}}}}}};
    facts.settings["depth"] = HOLE_DEPTH;
    facts.connectors.push_back(connector("last hole", "axis", {text("(n - 1) * pitch"), Value{0.0}, Value{0.0}}, {0, 0, -1}));
    facts.connectors.push_back(connector("end 1", "seat", {text("0 mm - first"), Value{0.0}, Value{mgn.height / 2}}, {1, 0, 0}));
    facts.connectors.push_back(connector("end 2", "seat", {text("length - first"), Value{0.0}, Value{mgn.height / 2}}, {-1, 0, 0}));
    return file(facts, drawing);
}

/** The carriage of an MGN rail, its screw face on the host and the rail above it along x. */
File carriage(const Mgn &mgn, const std::string &kind, double length, double along, double across) {
    Drawing drawing("carriage");
    drawing.setting("depth", "10 mm", true);
    drawing.block_at(0, 0, length, mgn.carriage_width, mgn.carriage_height - mgn.gap);
    const double rail_top = mgn.carriage_height - mgn.height;
    drawing.block_at(0, 0, length + 2, mgn.width + 0.4, mgn.height, {.operation = "cut", .offset = with_unit(rail_top - 0.2, false)});
    Facts facts{.id = "linear-carriage-" + lower(mgn.name + kind),
                .name = "Linear carriage " + mgn.name + kind,
                .shelf = "motion",
                .source = MGN_SOURCE,
                .standard = {},
                .bom = "Linear carriage " + mgn.name + kind,
                .tags = {"linear rail", "carriage", "block", "guide", mgn.name, "metric"},
                .exposed = {"depth"},
                .rows = {{mgn.name + kind, {}}},
                .footprint = {}};
    screw_holes(drawing, facts, corners(along, across), "3 mm", "3 mm", "3.4 mm");
    facts.connectors.push_back(connector("rail", "axis", {Value{0.0}, Value{0.0}, Value{mgn.carriage_height}}, {1, 0, 0}));
    return file(facts, drawing);
}

/** An LM8UU linear ball bearing with its two grooves, pressed or slid into its host. */
File linear_bearing() {
    Drawing drawing("bearing");
    drawing.disc("14.3 mm", "24 mm", {.reverse = true});
    drawing.disc("15 mm", "3.25 mm", {.operation = "join", .reverse = true});
    drawing.disc("15 mm", "15.3 mm", {.operation = "join", .reverse = true, .offset = "4.35 mm"});
    drawing.disc("15 mm", "3.25 mm", {.operation = "join", .reverse = true, .offset = "20.75 mm"});
    drawing.disc("8 mm", "30 mm", {.operation = "cut", .offset = "-27 mm"});
    drawing.setting("length", "24 mm");
    Facts facts{.id = "linear-bearing-lm8uu",
                .name = "Linear bearing LM8UU",
                .shelf = "motion",
                .source = "LM8UU: 8 × 15 × 24 mm as in the RepRap wiki; the grooves from the drawing library NopSCADlib",
                .standard = {},
                .bom = "Linear bearing LM8UU",
                .tags = {"bearing", "ball bushing", "rod", "guide", "metric"},
                .exposed = {},
                .rows = {{"LM8UU", {{"length", "24 mm"}}}},
                .footprint = {fitted(cut("15 mm", "length"), "slip")},
                .connectors = axis_and_seat()};
    facts.connectors.push_back(connector("far end", "seat", {Value{0.0}, Value{0.0}, Value{-24.0}}, {0, 0, 1}));
    return file(facts, drawing);
}

/** A stepper motor as its maker's drawing has it, in mm. */
struct Motor {
    std::string size, source;
    double flange, spacing, pilot, pilot_height, shaft, shaft_length, body;
    double plate;            ///< How thick the flange is where the body behind it is round; 0: a square body with threads in it.
    double hole, hole_depth; ///< Of the flange: the thread, or the hole all through it.
    std::string through;     ///< Of the screws in the host.
    double flat_length = 0;  ///< Of the flat on the shaft, from its end; 0: up to the pilot, because the maker does not say.
};

/** How much every one of these shafts is flattened, in mm. */
constexpr double SHAFT_FLAT = 0.5;

/** What a gear or a pulley needs to know of the shaft it goes on (R-MOT-005 C2), and the flat of it, away from x. */
void state_shaft(Drawing &drawing, double diameter, double length, double boss, double flat_length) {
    drawing.setting("shaft", with_unit(diameter, false));
    drawing.setting("shaft_flat", with_unit(SHAFT_FLAT, false));
    drawing.setting("shaft_length", with_unit(length, false));
    drawing.setting("boss", with_unit(boss, false));
    drawing.block_at(-diameter / 2 + SHAFT_FLAT - 1, 0, 2, diameter + 2, flat_length + 1,
                     {.operation = "cut", .reverse = true, .offset = with_unit(length - flat_length, false)});
}

/** The four wires of a stepper motor with two coils, leaving in the middle of a side near the back. */
Object stepper_wires(const Motor &motor) {
    const std::array<std::pair<const char *, const char *>, 4> wires{{{"A1", "black, coil A"}, {"A2", "green, coil A"}, {"B1", "red, coil B"}, {"B2", "blue, coil B"}}};
    Array pins, ends;
    for (std::size_t i = 0; i < wires.size(); ++i) {
        pins.push_back(pin(wires[i].first, wires[i].second));
        ends.push_back(wire_end(wires[i].first, {-3 + 2 * static_cast<double>(i), motor.flange / 2, motor.body - 8}));
    }
    return {{"prefix", text("M")}, {"word", text("MOTOR")}, {"pins", Value{std::move(pins)}}, {"offboard", Value{std::move(ends)}}};
}

/** A motor on its flange: the pilot and the shaft into the host, the body above. */
File motor(const Motor &motor) {
    Drawing drawing("motor");
    drawing.setting("body", with_unit(motor.body, false));
    drawing.setting("depth", "10 mm", true);
    const auto mm = [](double value) { return with_unit(value, false); };
    drawing.block_at(0, 0, motor.flange, motor.flange, motor.plate > 0 ? motor.plate : motor.body);
    if (motor.plate > 0)
        drawing.disc(mm(motor.flange), "body", {.operation = "join"});
    drawing.disc(mm(motor.pilot), mm(motor.pilot_height), {.operation = "join", .reverse = true});
    drawing.disc(mm(motor.shaft), mm(motor.shaft_length), {.operation = "join", .reverse = true});
    const double free_length = motor.shaft_length - motor.pilot_height;
    state_shaft(drawing, motor.shaft, motor.shaft_length, motor.pilot_height, motor.flat_length > 0 ? motor.flat_length : free_length);
    Facts facts{.id = "stepper-motor-nema-" + motor.size,
                .name = "NEMA " + motor.size + " stepper motor",
                .shelf = "motion",
                .source = motor.source + ". Other motors of this size have another length and shaft. The colours of its wires are those of Pololu's motors 1204, 2267 and 1205 "
                                          "for the sizes 14 and 17 (checked 2026-12-30), other makers have others: measure which two wires belong to one coil. Where the wires leave is HackCAD's own",
                .standard = "NEMA ICS 16",
                .bom = "NEMA " + motor.size + " stepper motor",
                .tags = {"motor", "stepper", "nema" + motor.size, "metric"},
                .exposed = {"depth"},
                .rows = {{json::write(Value{motor.body}) + " mm long", {{"body", mm(motor.body)}}}},
                .footprint = {fitted(cut(mm(motor.pilot), "depth"), "slip")}};
    screw_holes(drawing, facts, corners(motor.spacing, motor.spacing), mm(motor.hole), mm(motor.hole_depth), motor.through);
    facts.connectors.push_back(connector("shaft end", "axis", {Value{0.0}, Value{0.0}, Value{-motor.shaft_length}}, {0, 0, -1}));
    facts.top = "below"; // people draw a motor's mount looking at its shaft
    facts.electronic = stepper_wires(motor);
    return file(facts, drawing);
}

/** A wall of a mount beside the part, along y: 2 mm thick, 10 mm long and 8 mm high. */
Value clamping_wall(double x) {
    auto wall = cut_at({x, 0}, "2 mm", "8 mm");
    auto &fields = std::get<Object>(wall.content);
    fields["shape"] = text("slot");
    fields["length"] = text("10 mm");
    fields["top"] = text("8 mm");
    return wall;
}

/** The small gear motor of 12 × 10 mm: its boss, screws and shaft into the host, and a mount of two walls that clamp it. */
File gear_motor() {
    Drawing drawing("gearmotor");
    drawing.setting("body", "24 mm");
    drawing.setting("depth", "10 mm", true);
    drawing.setting("speed", "0"); // turns a minute without load; 0 is not stated
    drawing.block("12 mm", "10 mm", "body");
    drawing.disc("4 mm", "0.7 mm", {.operation = "join", .reverse = true});
    drawing.disc("3 mm", "10 mm", {.operation = "join", .reverse = true});
    state_shaft(drawing, 3, 10, 0.7, 9.3);
    Facts facts{.id = "gear-motor-n20",
                .name = "N20 gear motor",
                .shelf = "motion",
                .source = "Pololu's drawing of its Micro Metal Gearmotors without encoder, 3 April 2024. Gear motors of other makers have "
                          "another length and shaft. The speeds without load are those of its low-power motors at 6 V, from "
                          "pololu.com/category/60/micro-metal-gearmotors, checked 30 December 2026; the screw holes of 2 mm and the two clamping walls of the mount are our own design. The drawing shows two terminals at the back; their exact place is ours, and which one turns it which way is not stated",
                .standard = {},
                .bom = "N20 gear motor",
                .tags = {"motor", "gear motor", "n20", "metric"},
                .exposed = {"depth"},
                .rows = {{"Up to 380:1", {{"body", "24 mm"}}}, {"1000:1", {{"body", "27.5 mm"}}}},
                .footprint = {fitted(cut("4 mm", "depth"), "slip")},
                .connectors = axis_and_seat()};
    const std::pair<const char *, const char *> speeds[] = {{"5:1", "2500"}, {"10:1", "1300"}, {"15:1", "860"}, {"30:1", "450"}, {"50:1", "270"}, {"75:1", "180"}, {"100:1", "130"},
                                                            {"150:1", "90"}, {"210:1", "65"}, {"250:1", "54"}, {"298:1", "45"}, {"380:1", "36"}, {"1000:1", "13"}};
    for (const auto &[gears, speed] : speeds)
        facts.rows.push_back({std::string(gears) + ", 6 V, " + speed + " rpm", {{"body", gears == std::string("1000:1") ? "27.5 mm" : "24 mm"}, {"speed", speed}}});
    // Its two M1.6 threads are not drawn, because the drawing does not say how deep they are.
    const Place screws[] = {{4.5, 0}, {-4.5, 0}};
    for (const auto &screw : screws) {
        facts.footprint.push_back(cut_at(screw, "2 mm", "depth"));
        facts.connectors.push_back(connector("hole " + std::to_string(facts.footprint.size() - 1), "axis",
                                             {Value{screw[0]}, Value{screw[1]}, Value{0.0}}, {0, 0, -1}));
    }
    facts.connectors.push_back(connector("shaft end", "axis", {Value{0.0}, Value{0.0}, Value{-10.0}}, {0, 0, -1}));
    facts.top = "below";
    facts.electronic = Object{{"prefix", text("M")}, {"symbol", text("motor")}, {"word", text("MOTOR")}, {"pins", Value{Array{pin("1", "terminal"), pin("2", "terminal")}}},
                              {"offboard", Value{Array{wire_end("1", {-3, 0, 24}), wire_end("2", {3, 0, 24})}}}};
    facts.mount = Object{{"name", text("Motor mount")}, {"add", Value{Array{clamping_wall(7.2), clamping_wall(-7.2)}}}};
    return file(facts, drawing);
}

/** A GT2 pulley with a hub for its grub screws, or an idler without one; its teeth are not drawn. */
File pulley(bool idler) {
    Drawing drawing(idler ? "idler" : "pulley");
    drawing.setting("teeth", "20");
    drawing.setting("flange", "16 mm");
    drawing.setting("bore", "5 mm", true);
    drawing.setting("belt", "7 mm");
    const std::string hub = idler ? "" : "5.5 mm", above = idler ? "1 mm" : "6.5 mm";
    if (!idler)
        drawing.setting("hub", "16 mm");
    drawing.disc(idler ? "flange" : "hub", idler ? "1 mm" : hub);
    if (!idler)
        drawing.disc("flange", "1 mm", {.operation = "join", .offset = hub});
    // The outside of the teeth: the pitch circle of teeth 2 mm apart, less the 0.254 mm from the belt's cord to them.
    drawing.disc("teeth * 2 mm / 3.14159265 - 0.508 mm", "belt", {.operation = "join", .offset = above});
    drawing.disc("flange", "1 mm", {.operation = "join", .offset = above + " + belt"});
    drawing.disc("bore", "belt + 20 mm", {.operation = "cut", .offset = "-5 mm"});
    Facts facts{.id = idler ? "gt2-idler" : "gt2-pulley",
                .name = idler ? "GT2 idler" : "GT2 pulley",
                .shelf = "motion",
                .source = std::string("Outside of the teeth from the GT2 belt's pitch of 2 mm and its cord 0.254 mm above them; the flanges") +
                          (idler ? "" : ", the hub") + " and the widths are typical of pulleys for 6 mm belts, those with " +
                          (idler ? "" : "40 and ") + "60 teeth an estimate. The teeth are not drawn",
                .standard = {},
                .bom = idler ? "GT2 idler" : "GT2 pulley",
                .tags = {"pulley", "timing", "belt", "2gt", "metric"},
                .exposed = {"bore"},
                .rows = {},
                .footprint = {},
                .connectors = axis_and_seat()};
    facts.connectors.push_back(connector("belt", "axis", {Value{0.0}, Value{0.0}, text(above + " + belt / 2")}, {0, 0, 1}));
    std::vector<std::tuple<const char *, const char *, const char *>> sizes{
        {"16", "13 mm", "5 mm"}, {"20", idler ? "18 mm" : "16 mm", "5 mm"}, {"60", "42 mm", idler ? "5 mm" : "8 mm"}};
    if (!idler)
        sizes.insert(sizes.end() - 1, {"40", "28 mm", "8 mm"});
    for (const auto &[teeth, flange, bore] : sizes) {
        Row row{std::string(teeth) + " teeth", {{"teeth", teeth}, {"flange", flange}, {"bore", bore}}};
        if (!idler)
            row.second["hub"] = std::string(bore) == "8 mm" ? "20 mm" : flange;
        facts.rows.push_back(std::move(row));
    }
    return file(facts, drawing);
}

/** A GT2 belt, lying flat along x: a strip sawn to length, its teeth not drawn. */
File belt() {
    Drawing drawing("belt");
    drawing.setting("length", "500 mm", true);
    drawing.setting("w", "6 mm");
    drawing.block("length", "w", "1.38 mm");
    Facts facts{.id = "gt2-belt",
                .name = "GT2 belt",
                .shelf = "motion",
                .source = "Typical open GT2 belt: pitch 2 mm, 1.38 mm thick with its teeth, checked against the drawing library NopSCADlib; not one maker's "
                          "datasheet. The teeth are not drawn",
                .standard = {},
                .bom = "GT2 belt",
                .tags = {"timing belt", "2gt", "belt", "metric"},
                .exposed = {"length"},
                .rows = {{"6 mm wide", {{"w", "6 mm"}}}},
                .footprint = {},
                .connectors = axis_and_seat(),
                .process = "cut",
                .settings = length_limits()};
    for (const double end : {-1.0, 1.0})
        facts.connectors.push_back(connector(end < 0 ? "end 1" : "end 2", "seat", {text(end < 0 ? "length / -2" : "length / 2"), Value{0.0}, Value{0.69}},
                                             {-end, 0, 0}));
    return file(facts, drawing);
}

/**
 * A closed GT2 belt as a ring, for the list of what is sold (R-MOT-006 C3): the lengths are those of the cord, and the ring lies
 * round it as a belt round a pulley, 1.004 mm inside with its teeth and 0.376 mm outside.
 */
File belt_loop() {
    Drawing drawing("loop");
    drawing.setting("length", "200 mm");
    drawing.setting("w", "6 mm");
    drawing.disc("length / 3.14159265 + 0.752 mm", "w");
    drawing.disc("length / 3.14159265 - 2.008 mm", "w + 20 mm", {.operation = "cut", .offset = "-5 mm"});
    Facts facts{.id = "gt2-belt-loop",
                .name = "GT2 closed belt",
                .shelf = "motion",
                .source = "Lengths of closed GT2 belts, 6 mm wide, in the lists of 3dprintingcanada.com, filastruder.com (Gates 2GT), dfh.fm, west3d.com and "
                          "adafruit.com (product 1184), checked 2026-12-30; not every shop has every length. Thickness as the open GT2 belt; "
                          "drawn as a ring without teeth",
                .standard = {},
                .bom = "GT2 closed belt, 6 mm wide",
                .tags = {"timing belt", "2gt", "belt loop", "metric"},
                .exposed = {},
                .rows = {},
                .footprint = {},
                .connectors = axis_and_seat()};
    for (const int length : {150, 152, 180, 188, 200, 202, 208, 232, 264, 280, 450, 600, 616, 640, 660, 752, 784, 848, 930, 1100, 1140, 1164, 1220, 1228, 1850, 2400})
        facts.rows.push_back({std::to_string(length) + " mm", {{"length", std::to_string(length) + " mm"}}});
    return file(facts, drawing);
}

/**
 * A block that holds the two ends of an open GT2 belt (R-MOT-006 C5): each end is folded back on itself, teeth in teeth, and pushed
 * into the slot from above. `belt` is where the cord runs: x along the belt, z along the axes of the pulleys.
 */
File belt_clamp() {
    Drawing drawing("clamp");
    drawing.setting("slot", "2.2 mm", true);
    drawing.setting("screw", "3.4 mm", true);
    drawing.block("20 mm", "18 mm", "10 mm");
    drawing.block("30 mm", "slot", "20 mm", {.operation = "cut", .offset = "3 mm"});
    for (const double y : {-5.5, 5.5})
        drawing.disc_at({0, y}, "screw", "20 mm", {.operation = "cut", .offset = "-5 mm"});
    Facts facts{.id = "gt2-belt-clamp",
                .name = "GT2 belt clamp",
                .shelf = "motion",
                .source = "A simple block drawn for HackCAD, no part of a maker: its slot of 2.2 mm takes a 6 mm GT2 belt folded back on itself, about 2 mm "
                          "thick with the teeth in each other. The slot is a best guess that was not printed and tried; the screws are M3",
                .standard = {},
                .bom = "GT2 belt clamp",
                .tags = {"clamp", "timing belt", "2gt", "printed", "metric"},
                .exposed = {"slot", "screw"},
                .rows = {{"6 mm belt", {{"slot", "2.2 mm"}}}},
                .footprint = {},
                .connectors = axis_and_seat(),
                .process = "print"};
    facts.connectors.push_back(connector("belt", "axis", {Value{0.0}, Value{0.0}, Value{6.5}}, {0, 0, 1}));
    return file(facts, drawing);
}

/**
 * A solid V-wheel on its spacer: the screw through the host, an aluminium spacer of 6 mm, a shim and the wheel with its bearings.
 * The eccentric spacer has a boss in the host, and the screw beside its middle, so that turning it presses the wheel on.
 */
File wheel(bool eccentric) {
    constexpr double SPACER = 6, SHIM = 1, WIDE = 10.23, FLAT = 5.9, BEVEL = (WIDE - FLAT) / 2, BASE = SPACER + SHIM;
    const Place axle{eccentric ? 0.79 : 0, 0};
    const auto mm = [](double value) { return with_unit(value, false); };
    Drawing drawing("wheel");
    drawing.setting("depth", eccentric ? "6 mm" : "10 mm", true);
    drawing.setting("spacer", mm(SPACER));
    drawing.disc("10 mm", "spacer");
    if (eccentric)
        drawing.disc("7.1 mm", "2.5 mm", {.operation = "join", .reverse = true});
    drawing.disc_at(axle, "10 mm", mm(SHIM + WIDE / 2), {.operation = "join", .offset = mm(SPACER)});
    drawing.disc_at(axle, "23.9 mm", mm(FLAT), {.operation = "join", .offset = mm(BASE + BEVEL)});
    drawing.disc_at(axle, "23.9 mm", mm(BEVEL), {.operation = "join", .offset = mm(BASE + BEVEL + FLAT), .taper = 45});
    drawing.disc_at(axle, "23.9 mm", mm(BEVEL), {.operation = "join", .reverse = true, .offset = mm(-BASE - BEVEL), .taper = 45});
    drawing.disc_at(axle, "5 mm", "30 mm", {.operation = "cut", .offset = "-5 mm"});
    Facts facts{.id = eccentric ? "v-wheel-kit-eccentric" : "v-wheel-kit",
                .name = eccentric ? "V-wheel kit with eccentric spacer" : "V-wheel kit",
                .shelf = "motion",
                .source = std::string("OpenBuilds solid V wheel (23.9 mm, 10.23 mm wide, bore 5 mm) from the maker's page; its flat of 5.9 mm from the drawing "
                                      "bd-vslot") +
                          (eccentric ? "; eccentric spacer 6 mm long, 10 mm across from the maker's page, its boss of 7.1 mm and the 0.79 mm beside the middle from "
                                       "the drawing openscad-openbuilds"
                                     : "; spacer of 6 mm as in the maker's plates") +
                          ". The wheel, its bearings, shim and spacer are drawn as one body, without the screw M5 and its nut",
                .standard = {},
                .bom = eccentric ? "V-wheel kit with eccentric spacer" : "V-wheel kit",
                .tags = {"v wheel", "vwheel", "wheel", "gantry", "roller", "v-slot", "openbuilds", "metric"},
                .exposed = {"depth"},
                .rows = {{"Solid V-wheel, 6 mm spacer", {{"spacer", "6 mm"}}}},
                .footprint = {cut(eccentric ? "7.2 mm" : "5.5 mm", "depth")},
                .connectors = axis_and_seat()};
    facts.connectors.push_back(connector("wheel", "axis", {Value{axle[0]}, Value{0.0}, Value{BASE + WIDE / 2}}, {0, 0, 1}));
    return file(facts, drawing);
}

} // namespace

std::vector<File> motion_and_profiles() {
    const std::string songyang = "Drawing of Changzhou Songyang's motor ";
    const std::string flat = "; the flat of the shaft, 0.5 mm deep, from pololu.com/product/";
    const std::string along = ", checked 30 December 2026, which does not say how long it is: drawn up to the pilot";
    return {profile("v-slot-2020", "V-slot 2020", "2020", Profile({"#"}), {"20x20", "20 × 20"}),
            profile("v-slot-2040", "V-slot 2040", "2040", Profile({"#", "#"}), {"20x40", "20 × 40"}),
            profile("c-beam-40x80", "C-beam 40 × 80", "40 × 80", Profile({"####", "#..#"}), {"cbeam", "4080", "40x80"}),
            linear_rail(MGN9),
            linear_rail(MGN12),
            carriage(MGN9, "C", 28.9, 10, 15),
            carriage(MGN9, "H", 39.9, 16, 15),
            carriage(MGN12, "C", 34.7, 15, 20),
            carriage(MGN12, "H", 45.4, 20, 20),
            bar(true),
            bar(false),
            flange_nut(),
            nut_block(),
            linear_bearing(),
            motor({"14", songyang + "SY35ST28-0504A" + flat + "1208" + along, 35.2, 26, 22, 2, 5, 21, 28, 0, 3, 3.5, "3.4 mm"}),
            motor({"17", songyang + "SY42STH47-1206A" + flat + "1200" + along, 42.3, 31, 22, 2, 5, 24, 47, 0, 3, 4.5, "3.4 mm"}),
            motor({"23", songyang + "SY57STH56-2006A; the flat of the shaft, 0.5 mm deep and 15 mm long, from its drawing SY57STH76-2804A of the same series, checked 30 December 2026", 56.4, 47.14, 38.1, 1.6, 6.35, 20.6, 56, 5, 5, 5, "5 mm", 15}),
            gear_motor(),
            pulley(false),
            pulley(true),
            belt(),
            belt_loop(),
            belt_clamp(),
            wheel(false),
            wheel(true)};
}

} // namespace recipes
