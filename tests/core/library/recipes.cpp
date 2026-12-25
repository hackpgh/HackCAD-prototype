// The recipes of the built-in library: screws, nuts, washers, standoffs, heat-set inserts, a magnet and a bearing
// (R-LIB-003). Each part is drawn once with commands, on settings that its sizes change; the sizes come from the tables
// below. The part's frame: the seat on z = 0, the axis along z, what goes into the host below it.
#include "recipes.h"

#include "core/document.h"
#include "core/json.h"
#include "core/model.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace recipes {
namespace {

using json::Array;
using json::Object;
using json::Value;

/** A text value. */
Value text(const std::string &value) { return Value{value}; }

/** How a step goes, beyond its section and distance. */
struct Way {
    std::string operation = "new_body"; ///< Or `join` or `cut`, of the first body.
    bool reverse = false;               ///< Down, into the host.
    std::string offset = {};            ///< Where it starts, along the way it goes; empty for the seat.
    double taper = 0;
};

/** Draws one part with the commands of the app. */
class Drawing {
  public:
    /** @param name of the part in a project: one that a formula can use, such as `screw` for `screw.length`. */
    explicit Drawing(const std::string &name) { run("create_part", Object{{"name", text(name)}}); }

    /** A setting of the part, open to change in a project when `exposed`. */
    void setting(const std::string &name, const std::string &formula, bool exposed = false) {
        Object args{{"name", text(name)}, {"formula", text(formula)}, {"part", text("part-1")}};
        if (exposed)
            args["exposed"] = Value{true};
        run("add_parameter", std::move(args));
    }

    /** A round section of a diameter on the seat plane, extruded. */
    void disc(const std::string &diameter, const std::string &distance, const Way &way = {}) {
        const auto sketch = new_sketch();
        run("draw_shape", Object{{"feature", text(sketch)}, {"shape", text("circle")}, {"points", points(1)}, {"values", Value{Array{text(diameter)}}}});
        extrude(sketch, "circle-1", distance, way);
    }

    /** A rectangle of a width along x and a length along y, centred on the axis of the seat plane, extruded. */
    void block(const std::string &width, const std::string &length, const std::string &distance, const Way &way = {}) {
        const auto sketch = new_sketch();
        run("draw_shape", Object{{"feature", text(sketch)},
                                 {"shape", text("centred_rectangle")},
                                 {"points", Value{Array{Value{Array{Value{0.0}, Value{0.0}}}, Value{Array{Value{1.0}, Value{1.0}}}}}},
                                 {"values", Value{Array{text(width), text(length)}}}});
        extrude(sketch, region_of(sketch), distance, way);
    }

    /** A rectangle about a point of the seat plane, extruded. Its place and sizes are numbers in mm, for a body without settings. */
    void block_at(double x, double y, double width, double length, double distance, const Way &way = {}) {
        const auto sketch = new_sketch();
        const auto corner = [&](double side) { return Value{Array{Value{x + side * width / 2}, Value{y + side * length / 2}}}; };
        run("draw_shape", Object{{"feature", text(sketch)}, {"shape", text("rectangle")}, {"points", Value{Array{corner(-1), corner(1)}}}});
        extrude(sketch, region_of(sketch), json::write(Value{distance}) + " mm", way);
    }

    /** A hexagon of a width across its flats on the seat plane, extruded. */
    void hexagon(const std::string &across, const std::string &distance, const Way &way = {}) {
        const auto sketch = new_sketch();
        run("draw_shape", Object{{"feature", text(sketch)},
                                 {"shape", text("polygon")},
                                 {"sides", Value{6.0}},
                                 {"points", points(1.2)},
                                 {"values", Value{Array{text("(" + across + ") * 1.1547005383792515")}}}});
        extrude(sketch, region_of(sketch), distance, way);
    }

    /** The settings and the part, as document.json has them. */
    std::pair<Value, Value> result() const {
        const auto document = core::to_json(*document_.snapshot());
        const auto *parameters = document.member("parameters"); // a machine has none
        return {parameters ? *parameters : Value{Array{}}, document.member("parts")->as<Array>()->front()};
    }

  private:
    void run(const std::string &type, Object args) {
        const Object command{{"schema", Value{1.0}}, {"id", text("r" + std::to_string(++last_))}, {"type", text(type)}, {"args", Value{std::move(args)}}};
        const auto done = document_.execute(json::write(Value{command}));
        if (const auto *refusal = std::get_if<core::Refusal>(&done))
            throw std::runtime_error(type + ": " + refusal->reason);
    }

    static Value points(double radius) { return Value{Array{Value{Array{Value{0.0}, Value{0.0}}}, Value{Array{Value{radius}, Value{0.0}}}}}; }

    std::string new_sketch() {
        run("add_sketch", Object{{"part", text("part-1")},
                                 {"attachment", Value{Object{{"plane", text("top")}, {"offset", Value{0.0}}}}},
                                 {"entities", Value{Array{}}},
                                 {"constraints", Value{Array{}}}});
        return "sketch-" + std::to_string(++sketches_);
    }

    /** The region inside the last polygon of a sketch. */
    std::string region_of(const std::string &sketch) const {
        const auto model = document_.snapshot();
        for (const auto &feature : model->parts.front()->features)
            if (feature->id == sketch) {
                const auto read = sketch::from_json(feature->params);
                if (const auto *problem = std::get_if<std::string>(&read))
                    throw std::runtime_error(sketch + ": " + *problem);
                const auto found = sketch::regions(std::get<sketch::Sketch>(read));
                if (found.list.size() != 1)
                    throw std::runtime_error(sketch + " has " + std::to_string(found.list.size()) + " regions");
                return found.list.front().name;
            }
        throw std::runtime_error("no sketch " + sketch);
    }

    void extrude(const std::string &sketch, const std::string &region, const std::string &distance, const Way &way) {
        Object args{{"part", text("part-1")}, {"sketch", text(sketch)}, {"regions", Value{Array{text(region)}}}, {"distance", text(distance)}};
        if (way.operation != "new_body") {
            args["operation"] = text(way.operation);
            args["body"] = text("extrude-1");
        }
        if (way.reverse)
            args["reverse"] = Value{true};
        if (!way.offset.empty())
            args["offset"] = text(way.offset);
        if (way.taper != 0)
            args["taper"] = Value{way.taper};
        run("add_extrude", std::move(args));
    }

    core::Document document_;
    int last_ = 0, sketches_ = 0;
};

/** One row of a size table: its name and the formulas of the settings it sets. */
using Row = std::pair<std::string, std::map<std::string, std::string>>;

/** What a file says beyond its drawing. */
struct Facts {
    std::string id, name, shelf, source, standard, bom;
    std::vector<std::string> tags, exposed;
    std::vector<Row> rows;
    Array footprint;
    std::string version = "1.0.0";
    std::string mode = {};  ///< How it is inserted unless people choose; empty: from its footprint.
    Array connectors = {};  ///< Empty: an axis and a seat at the origin.
    std::optional<Object> machine = {}; ///< The travel box and feet of a machine (R-LIB-012).
};

/** A cut of the footprint: a cylinder, or a cone from `diameter` at `top` to `diameter2` at the bottom. */
Value cut(const std::string &diameter, const std::string &depth, const std::string &diameter2 = "") {
    Object one{{"shape", text(diameter2.empty() ? "cylinder" : "cone")}, {"diameter", text(diameter)}, {"top", text("0 mm")}, {"depth", text(depth)}};
    if (!diameter2.empty())
        one["diameter2"] = text(diameter2);
    return Value{std::move(one)};
}

/** A cut that the host's printer or machine widens or narrows by its gap for a fit (R-LIB-006 C4). */
Value fitted(Value cut, const std::string &fit) {
    std::get<Object>(cut.content)["fit"] = text(fit);
    return cut;
}

/** The file of a part. */
File file(const Facts &facts, const Drawing &drawing) {
    const auto [parameters, part] = drawing.result();
    Array sizes, exposed, tags;
    for (const auto &[name, values] : facts.rows) {
        Object row;
        for (const auto &[key, formula] : values)
            row[key] = text(formula);
        sizes.push_back(Value{Object{{"name", text(name)}, {"values", Value{std::move(row)}}}});
    }
    for (const auto &one : facts.exposed)
        exposed.push_back(text(one));
    for (const auto &one : facts.tags)
        tags.push_back(text(one));
    const auto frame = [](const char *name, const char *kind, double z) {
        return Value{Object{{"name", text(name)}, {"kind", text(kind)}, {"at", Value{Array{Value{0.0}, Value{0.0}, Value{0.0}}}},
                            {"direction", Value{Array{Value{0.0}, Value{0.0}, Value{z}}}}}};
    };
    Object metadata{{"source", text(facts.source)}, {"standard", text(facts.standard)}, {"tags", Value{std::move(tags)}},
                    {"bom", text(facts.bom)}, {"bought", Value{true}}};
    if (!facts.mode.empty())
        metadata["mode"] = text(facts.mode);
    Object whole{{"format", Value{1.0}},
                 {"id", text(facts.id)},
                 {"version", text(facts.version)},
                 {"name", text(facts.name)},
                 {"shelf", text(facts.shelf)},
                 {"exposed", Value{std::move(exposed)}},
                 {"parameters", parameters},
                 {"part", part},
                 {"sizes", Value{std::move(sizes)}},
                 {"connectors", Value{facts.connectors.empty() ? Array{frame("axis", "axis", -1), frame("seat", "seat", 1)} : facts.connectors}},
                 {"footprint", Value{facts.footprint}},
                 {"metadata", Value{metadata}}};
    if (facts.machine)
        whole["machine"] = Value{*facts.machine};
    return {facts.id + ".json", json::write(Value{whole}) + "\n"};
}

// --- Sizes. Metric in millimetres, inch sizes in inches.

/** A thread size and the sizes of the parts made for it. */
struct Thread {
    std::string name; ///< `M3`, `#4-40`, `1/4-20`.
    double d, clearance;
    double cap_head, cap_height, cap_key;   ///< Socket head cap screw.
    double button_head, button_height, button_key;
    double flat_head, flat_key;
    double nut_width, nut_height, nyloc_height;
    double washer_hole, washer_outside, washer_thickness;
    std::pair<int, int> cap_lengths, button_lengths, flat_lengths; ///< First and last index into the lengths of its system.
};

// ISO 4762, ISO 7380-1, ISO 10642, ISO 4032, DIN 985, ISO 7089; clearance ISO 273 medium. M2 and M2.5 button and flat heads,
// and nyloc heights below M3, from common catalogues.
const std::vector<Thread> METRIC = {
    {"M2", 2, 2.4, 3.8, 2, 1.5, 3.5, 1.3, 1.3, 4.4, 1.3, 4, 1.6, 2.9, 2.2, 5, 0.3, {0, 8}, {0, 5}, {0, 7}},
    {"M2.5", 2.5, 2.9, 4.5, 2.5, 2, 4.7, 1.5, 1.5, 5.5, 1.5, 5, 2, 3.1, 2.7, 6, 0.5, {1, 9}, {0, 7}, {1, 8}},
    {"M3", 3, 3.4, 5.5, 3, 2.5, 5.7, 1.65, 2, 6.72, 2, 5.5, 2.4, 4, 3.2, 7, 0.5, {1, 10}, {1, 9}, {1, 10}},
    {"M4", 4, 4.5, 7, 4, 3, 7.6, 2.2, 2.5, 8.96, 2.5, 7, 3.2, 5, 4.3, 9, 0.8, {2, 13}, {2, 10}, {2, 13}},
    {"M5", 5, 5.5, 8.5, 5, 4, 9.5, 2.75, 3, 11.2, 3, 8, 4.7, 5, 5.3, 10, 1, {3, 15}, {3, 13}, {3, 15}},
    {"M6", 6, 6.6, 10, 6, 5, 10.5, 3.3, 4, 13.44, 4, 10, 5.2, 6, 6.4, 12, 1.6, {4, 17}, {4, 13}, {4, 17}},
    {"M8", 8, 9, 13, 8, 6, 14, 4.4, 5, 17.92, 5, 13, 6.8, 8, 8.4, 16, 1.6, {5, 18}, {5, 15}, {5, 18}},
};
const std::vector<double> METRIC_LENGTHS = {4, 5, 6, 8, 10, 12, 16, 20, 25, 30, 35, 40, 45, 50, 55, 60, 65, 70, 80};

// ASME B18.3 (socket head, button head and flat head cap screws), ASME B18.2.2 (hex nuts), SAE flat washers (ASME B18.22.1
// type A narrow); close-fit clearance drills. Nyloc heights from common catalogues.
const std::vector<Thread> INCH = {
    {"#4-40", 0.112, 0.1285, 0.183, 0.112, 0.09375, 0.213, 0.059, 0.078125, 0.255, 0.0625, 0.25, 0.09375, 0.15625, 0.125, 0.3125, 0.032, {0, 5}, {0, 4}, {0, 5}},
    {"#6-32", 0.138, 0.1495, 0.226, 0.138, 0.109375, 0.262, 0.075, 0.078125, 0.307, 0.078125, 0.3125, 0.109375, 0.1875, 0.156, 0.375, 0.049, {0, 7}, {0, 5}, {1, 7}},
    {"#8-32", 0.164, 0.177, 0.270, 0.164, 0.140625, 0.312, 0.087, 0.09375, 0.359, 0.09375, 0.34375, 0.125, 0.234375, 0.188, 0.4375, 0.049, {0, 7}, {0, 5}, {1, 7}},
    {"#10-32", 0.190, 0.201, 0.312, 0.190, 0.15625, 0.361, 0.100, 0.125, 0.411, 0.125, 0.375, 0.125, 0.234375, 0.219, 0.5, 0.049, {1, 8}, {1, 6}, {2, 8}},
    {"1/4-20", 0.250, 0.266, 0.375, 0.250, 0.1875, 0.437, 0.132, 0.15625, 0.531, 0.15625, 0.4375, 0.21875, 0.3125, 0.281, 0.625, 0.065, {2, 9}, {2, 7}, {2, 9}},
};
const std::vector<std::pair<double, std::string>> INCH_LENGTHS = {{0.25, "1/4"}, {0.375, "3/8"}, {0.5, "1/2"}, {0.625, "5/8"},  {0.75, "3/4"},
                                                                  {1, "1"},       {1.25, "1 1/4"}, {1.5, "1 1/2"}, {2, "2"},       {2.5, "2 1/2"}};

/** A number with its unit, as a formula. */
std::string with_unit(double value, bool inch) {
    auto written = json::write(Value{value});
    return written + (inch ? " in" : " mm");
}

/** The name of a length, such as `8` or `1 1/4 in`. */
std::string length_name(std::size_t index, bool inch) {
    return inch ? INCH_LENGTHS[index].second + " in" : json::write(Value{METRIC_LENGTHS[index]});
}

double length_of(std::size_t index, bool inch) { return inch ? INCH_LENGTHS[index].first : METRIC_LENGTHS[index]; }

/** The three kinds of screw head. */
enum class Head { cap, button, flat };

File screw(Head head, bool inch) {
    const auto &threads = inch ? INCH : METRIC;
    const char *heads[] = {"Socket head cap screw", "Button head screw", "Flat head screw"};
    const std::string kind = heads[static_cast<int>(head)];
    const auto first = threads.front();
    const auto head_of = [&](const Thread &thread) {
        switch (head) {
        case Head::cap: return std::tuple{thread.cap_head, thread.cap_height, thread.cap_key, thread.cap_lengths};
        case Head::button: return std::tuple{thread.button_head, thread.button_height, thread.button_key, thread.button_lengths};
        case Head::flat: break;
        }
        return std::tuple{thread.flat_head, 0.0, thread.flat_key, thread.flat_lengths};
    };
    // Metric flat heads are 90° countersunk, inch ones 82°: the head is as high as half its overhang over tan(45°) or tan(41°).
    const std::string slope = inch ? " * 0.5752" : " / 2";
    Drawing drawing("screw");
    drawing.setting("d", with_unit(first.d, inch));
    drawing.setting("dk", with_unit(std::get<0>(head_of(first)), inch));
    if (head == Head::flat)
        drawing.setting("k", "(dk - d)" + slope);
    else
        drawing.setting("k", with_unit(std::get<1>(head_of(first)), inch));
    drawing.setting("s", with_unit(std::get<2>(head_of(first)), inch));
    drawing.setting("t", head == Head::flat ? "k * 0.6" : "k * 0.5");
    drawing.setting("clearance", with_unit(first.clearance, inch));
    drawing.setting("length", with_unit(length_of(static_cast<std::size_t>(std::get<3>(head_of(first)).first), inch), true));
    if (head == Head::flat) {
        drawing.disc("dk", "k", {.reverse = true, .taper = inch ? 41.0 : 45.0});
        drawing.disc("d", "length", {.operation = "join", .reverse = true});
        drawing.hexagon("s", "t * 2", {.operation = "cut", .offset = "-t"});
    } else {
        drawing.disc("dk", "k", {.taper = head == Head::button ? 30.0 : 0.0});
        drawing.disc("d", "length", {.operation = "join", .reverse = true});
        drawing.hexagon("s", "t * 2", {.operation = "cut", .offset = "k - t"});
    }
    Facts facts{.id = std::string(head == Head::cap ? "socket-head-cap-screw" : head == Head::button ? "button-head-screw" : "flat-head-screw") +
                      (inch ? "-inch" : "-metric"),
                .name = kind + (inch ? " (inch)" : " (metric)"),
                .shelf = "hardware",
                .source = {},
                .standard = {},
                .bom = kind,
                .tags = {"screw", "bolt", "hex socket", "allen", inch ? "imperial" : "metric"},
                .exposed = {"length"},
                .rows = {},
                .footprint = {}};
    const char *metric_standards[] = {"ISO 4762", "ISO 7380-1", "ISO 10642"};
    facts.standard = inch ? "ASME B18.3" : metric_standards[static_cast<int>(head)];
    facts.source = facts.standard + "; clearance holes " + (inch ? "close fit" : "ISO 273, medium");
    if (head == Head::cap)
        facts.tags.emplace_back("SHCS");
    if (head == Head::flat) {
        facts.tags.emplace_back("countersunk");
        facts.footprint.push_back(cut("dk + " + with_unit(inch ? 0.016 : 0.4, inch), "(dk + " + with_unit(inch ? 0.016 : 0.4, inch) + " - clearance)" + slope, "clearance"));
    }
    facts.footprint.push_back(cut("clearance", "length"));
    for (const auto &thread : threads) {
        const auto [dk, k, s, lengths] = head_of(thread);
        for (auto index = static_cast<std::size_t>(lengths.first); index <= static_cast<std::size_t>(lengths.second); ++index) {
            std::map<std::string, std::string> values{{"d", with_unit(thread.d, inch)},
                                                      {"dk", with_unit(dk, inch)},
                                                      {"s", with_unit(s, inch)},
                                                      {"clearance", with_unit(thread.clearance, inch)},
                                                      {"length", with_unit(length_of(index, inch), inch)}};
            if (head != Head::flat)
                values["k"] = with_unit(k, inch);
            facts.rows.emplace_back(thread.name + " × " + length_name(index, inch), std::move(values));
        }
    }
    return file(facts, drawing);
}

/** Hex nuts, nylon-insert lock nuts and flat washers: on the seat, around a clearance hole as deep as `depth`. */
enum class Seated { nut, nyloc, washer };

File seated(Seated what, bool inch) {
    const auto &threads = inch ? INCH : METRIC;
    const auto &first = threads.front();
    const char *names[] = {"Hex nut", "Nyloc nut", "Flat washer"};
    const std::string kind = names[static_cast<int>(what)];
    Drawing drawing(what == Seated::washer ? "washer" : "nut");
    const auto row = [&](const Thread &thread) {
        std::map<std::string, std::string> values{{"d", with_unit(what == Seated::washer ? thread.washer_hole : thread.d, inch)},
                                                  {"clearance", with_unit(thread.clearance, inch)}};
        if (what == Seated::washer) {
            values["outside"] = with_unit(thread.washer_outside, inch);
            values["h"] = with_unit(thread.washer_thickness, inch);
        } else {
            values["s"] = with_unit(thread.nut_width, inch);
            values["h"] = with_unit(what == Seated::nut ? thread.nut_height : thread.nyloc_height, inch);
        }
        return values;
    };
    for (const auto &[name, formula] : row(first))
        drawing.setting(name, formula);
    drawing.setting("depth", "10 mm", true);
    if (what == Seated::washer)
        drawing.disc("outside", "h");
    else if (what == Seated::nut)
        drawing.hexagon("s", "h");
    else {
        drawing.hexagon("s", "h * 0.75");
        drawing.disc("s * 0.95", "h * 0.25", {.operation = "join", .offset = "h * 0.75"});
    }
    drawing.disc("d", "h * 3", {.operation = "cut", .offset = "-h"});
    const char *ids[] = {"hex-nut", "nyloc-nut", "flat-washer"};
    const char *metric_standards[] = {"ISO 4032", "DIN 985", "ISO 7089"};
    const char *inch_standards[] = {"ASME B18.2.2", "Common catalogue sizes", "ASME B18.22.1, type A narrow (SAE)"};
    Facts facts{.id = std::string(ids[static_cast<int>(what)]) + (inch ? "-inch" : "-metric"),
                .name = kind + (inch ? " (inch)" : " (metric)"),
                .shelf = "hardware",
                .source = (inch ? inch_standards : metric_standards)[static_cast<int>(what)],
                .standard = what == Seated::nyloc && inch ? "" : (inch ? inch_standards : metric_standards)[static_cast<int>(what)],
                .bom = kind,
                .tags = {what == Seated::washer ? "washer" : "nut", inch ? "imperial" : "metric"},
                .exposed = {"depth"},
                .rows = {},
                .footprint = {cut("clearance", "depth")}};
    if (what == Seated::nyloc) {
        facts.tags.insert(facts.tags.end(), {"lock nut", "nylock", "nylon insert"});
        if (!inch)
            facts.source += "; heights below M3 from common catalogues";
    }
    for (const auto &thread : threads)
        facts.rows.emplace_back(thread.name, row(thread));
    return file(facts, drawing);
}

File standoff() {
    Drawing drawing("standoff");
    drawing.setting("d", "3 mm");
    drawing.setting("s", "5.5 mm");
    drawing.setting("clearance", "3.4 mm");
    drawing.setting("length", "10 mm", true);
    drawing.setting("depth", "10 mm", true);
    drawing.hexagon("s", "length");
    drawing.disc("d", "length * 3", {.operation = "cut", .offset = "-length"});
    Facts facts{.id = "hex-standoff",
                .name = "Hex standoff, female–female",
                .shelf = "hardware",
                .source = "Typical brass hex standoff; not one maker's datasheet",
                .standard = {},
                .bom = "Hex standoff",
                .tags = {"standoff", "spacer", "pcb", "metric"},
                .exposed = {"length", "depth"},
                .rows = {},
                .footprint = {cut("clearance", "depth")}};
    const std::pair<const char *, std::vector<int>> sizes[] = {{"M2.5", {6, 8, 10, 12, 15, 20}}, {"M3", {5, 6, 8, 10, 12, 15, 20, 25}}};
    for (const auto &[name, lengths] : sizes)
        for (const auto length : lengths) {
            const bool little = std::string(name) == "M2.5";
            facts.rows.emplace_back(std::string(name) + " × " + std::to_string(length),
                                    std::map<std::string, std::string>{{"d", little ? "2.5 mm" : "3 mm"},
                                                                       {"s", little ? "5 mm" : "5.5 mm"},
                                                                       {"clearance", little ? "2.9 mm" : "3.4 mm"},
                                                                       {"length", std::to_string(length) + " mm"}});
        }
    return file(facts, drawing);
}

File insert() {
    Drawing drawing("insert");
    drawing.setting("d", "3 mm");
    drawing.setting("outside", "4.6 mm");
    drawing.setting("L", "5.7 mm");
    drawing.setting("hole", "4 mm");
    drawing.disc("outside", "L", {.reverse = true});
    drawing.disc("d", "L * 3", {.operation = "cut", .offset = "L * -2"});
    Facts facts{.id = "heat-set-insert",
                .name = "Heat-set insert",
                .shelf = "hardware",
                .source = "Typical brass heat-set insert for 3D prints; not one maker's datasheet",
                .standard = {},
                .bom = "Heat-set insert",
                .tags = {"insert", "threaded insert", "brass", "3d print"},
                .exposed = {},
                .rows = {},
                .footprint = {cut("hole", "L")}};
    // d, outside diameter, length, recommended hole: millimetres, the last in inches.
    const std::tuple<const char *, const char *, const char *, const char *, const char *> sizes[] = {
        {"M2", "2 mm", "3.6 mm", "3 mm", "3.2 mm"},          {"M2.5", "2.5 mm", "4 mm", "4 mm", "3.5 mm"},
        {"M3", "3 mm", "4.6 mm", "5.7 mm", "4 mm"},          {"M4", "4 mm", "6.3 mm", "8.1 mm", "5.6 mm"},
        {"M5", "5 mm", "7.1 mm", "9.5 mm", "6.4 mm"},        {"1/4-20", "0.25 in", "0.355 in", "0.5 in", "0.315 in"}};
    for (const auto &[name, d, outside, length, hole] : sizes)
        facts.rows.emplace_back(name, std::map<std::string, std::string>{{"d", d}, {"outside", outside}, {"L", length}, {"hole", hole}});
    return file(facts, drawing);
}

/** A round part that is pressed into a pocket of its own size: a disc magnet or a ball bearing. */
File pressed(bool bearing) {
    Drawing drawing(bearing ? "bearing" : "magnet");
    drawing.setting("outside", bearing ? "22 mm" : "6 mm");
    drawing.setting("h", bearing ? "7 mm" : "2 mm");
    drawing.disc("outside", "h", {.reverse = true});
    if (bearing) {
        drawing.setting("bore", "8 mm");
        drawing.disc("bore", "h * 3", {.operation = "cut", .offset = "h * -2"});
    }
    Facts facts{.id = bearing ? "ball-bearing-608" : "disc-magnet",
                .name = bearing ? "Ball bearing 608" : "Disc magnet",
                .shelf = bearing ? "motion" : "hardware",
                .source = bearing ? "ISO 15 (608: 8 mm bore, 22 mm outside, 7 mm wide)" : "Nominal size; magnets differ by maker",
                .standard = bearing ? "ISO 15" : "",
                .bom = bearing ? "608 ball bearing" : "Disc magnet",
                .tags = bearing ? std::vector<std::string>{"bearing", "skate bearing", "608zz", "metric"}
                                : std::vector<std::string>{"magnet", "neodymium", "press fit", "metric"},
                .exposed = {},
                .rows = {{bearing ? "608" : "6 × 2 mm", bearing ? std::map<std::string, std::string>{{"outside", "22 mm"}, {"h", "7 mm"}, {"bore", "8 mm"}}
                                                                 : std::map<std::string, std::string>{{"outside", "6 mm"}, {"h", "2 mm"}}}},
                .footprint = {fitted(cut("outside", "h"), "press")},
                .version = "1.1.0"};
    return file(facts, drawing);
}

/**
 * A T-track let into a bench or table top: a bar as wide and deep as its slot, flush with the top, screwed down through
 * pilot holes in the middle and an inch from each end (R-LIB-006 C5). Its slot is cut with the machine's slip fit.
 */
File track() {
    Drawing drawing("track");
    drawing.setting("w", "0.75 in");
    drawing.setting("d", "0.375 in");
    drawing.setting("L", "24 in", true);
    drawing.setting("pilot", "2.8 mm");
    drawing.block("w", "L", "d", {.reverse = true});
    Array footprint{fitted(Value{Object{{"shape", text("slot")}, {"diameter", text("w")}, {"length", text("L")}, {"top", text("0 mm")},
                                        {"depth", text("d")}}},
                           "slip")};
    for (const char *y : {"0 mm", "L / 2 - 1 in", "1 in - L / 2"})
        footprint.push_back(Value{Object{{"shape", text("cylinder")}, {"diameter", text("pilot")}, {"top", text("0 mm")},
                                         {"depth", text("d + 6 mm")}, {"y", text(y)}}});
    const Value centre_line{Object{{"name", text("centre line")}, {"kind", text("axis")},
                                   {"at", Value{Array{Value{0.0}, Value{0.0}, Value{0.0}}}},
                                   {"direction", Value{Array{Value{0.0}, Value{1.0}, Value{0.0}}}}}};
    Facts facts{.id = "t-track",
                .name = "T-track",
                .shelf = "hardware",
                .source = "Typical 3/4 in aluminium T-track for woodworking; not one maker's datasheet",
                .standard = {},
                .bom = "T-track",
                .tags = {"t-track", "track", "woodworking", "jig", "inch"},
                .exposed = {"L"},
                .rows = {{"3/4 in", {{"w", "0.75 in"}, {"d", "0.375 in"}}}},
                .footprint = std::move(footprint),
                .version = "1.0.0",
                .mode = "footprint",
                .connectors = {centre_line, Value{Object{{"name", text("seat")}, {"kind", text("seat")},
                                                         {"at", Value{Array{Value{0.0}, Value{0.0}, Value{0.0}}}},
                                                         {"direction", Value{Array{Value{0.0}, Value{0.0}, Value{1.0}}}}}}}};
    return file(facts, drawing);
}

/**
 * The Shapeoko 3 XL router, simplified (R-LIB-012 C5): the outside 45 x 24 x 16 in of the maker's page and the bed board
 * 1041.4 x 580 mm of the maker's drawing S3XLWB; the travel 812 x 406 x 76 mm of the specification (R-CAM-004). Nobody publishes
 * where the travel lies, how high the bed is and where the feet are: the travel is over the middle of the bed, and the bed and
 * the feet are as high and as large as they look.
 */
File shapeoko() {
    constexpr double WIDTH = 1143, DEPTH = 609.6, HEIGHT = 406.4, BED_WIDTH = 1041.4, BED_DEPTH = 580;
    constexpr double FOOT_HEIGHT = 20, BED_TOP = 60;       // not published
    constexpr double RAIL = (WIDTH - BED_WIDTH) / 2;       // what the bed leaves at each side
    constexpr double RAIL_X = (WIDTH - RAIL) / 2, FOOT_Y = (DEPTH - RAIL) / 2;
    constexpr double GANTRY = 70, GANTRY_Y = (DEPTH - GANTRY) / 2; // parked at the back, out of the travel box
    constexpr double TRAVEL_X = 812, TRAVEL_Y = 406, TRAVEL_Z = 76;
    const auto from = [](double z) { return json::write(Value{z}) + " mm"; };
    Drawing drawing("machine");
    drawing.block_at(0, 0, BED_WIDTH, BED_DEPTH, BED_TOP - FOOT_HEIGHT, {.offset = from(FOOT_HEIGHT)});
    for (const double side : {-1.0, 1.0}) {
        drawing.block_at(side * RAIL_X, 0, RAIL, DEPTH, 100, {.operation = "join", .offset = from(FOOT_HEIGHT)});
        for (const double end : {-1.0, 1.0})
            drawing.block_at(side * RAIL_X, end * FOOT_Y, RAIL, RAIL, FOOT_HEIGHT, {.operation = "join"});
        drawing.block_at(side * RAIL_X, GANTRY_Y, RAIL, GANTRY, 200, {.operation = "join", .offset = from(FOOT_HEIGHT + 100)});
    }
    drawing.block_at(0, GANTRY_Y, BED_WIDTH, GANTRY, 80, {.operation = "join", .offset = from(220)});
    drawing.block_at(0, GANTRY_Y, 100, GANTRY, HEIGHT - 160, {.operation = "join", .offset = from(160)}); // the carriage with the router
    const auto point = [](std::vector<double> at) {
        Array list;
        for (const double one : at)
            list.push_back(Value{one});
        return Value{std::move(list)};
    };
    Array feet;
    for (const double end : {-1.0, 1.0})
        for (const double side : {-1.0, 1.0})
            feet.push_back(Value{Object{{"at", point({side * RAIL_X, end * FOOT_Y})}, {"size", point({RAIL, RAIL})}}});
    Facts facts{.id = "shapeoko-3-xl",
                .name = "Shapeoko 3 XL",
                .shelf = "machines",
                .source = "Outside size: Carbide 3D's product page (45 × 24 × 16 in); bed: Carbide 3D's wasteboard drawing S3XLWB; travel: 812 × 406 × "
                          "76 mm as in HackCAD's machine data. The body is simplified. The feet, the height of the bed and the place of the "
                          "travel above it are estimates: measure your machine",
                .standard = {},
                .bom = "Shapeoko 3 XL",
                .tags = {"cnc", "router", "machine", "carbide 3d", "mill"},
                .exposed = {},
                .rows = {},
                .footprint = {},
                .mode = "reference",
                .machine = Object{{"travel", Value{Object{{"from", point({-TRAVEL_X / 2, -TRAVEL_Y / 2, BED_TOP})},
                                                          {"to", point({TRAVEL_X / 2, TRAVEL_Y / 2, BED_TOP + TRAVEL_Z})}}}},
                                  {"feet", Value{std::move(feet)}}}};
    return file(facts, drawing);
}

} // namespace

std::vector<File> all() {
    std::vector<File> files;
    for (const bool inch : {false, true}) {
        for (const auto head : {Head::cap, Head::button, Head::flat})
            files.push_back(screw(head, inch));
        for (const auto what : {Seated::nut, Seated::nyloc, Seated::washer})
            files.push_back(seated(what, inch));
    }
    files.push_back(standoff());
    files.push_back(insert());
    files.push_back(pressed(false));
    files.push_back(pressed(true));
    files.push_back(track());
    files.push_back(shapeoko());
    std::sort(files.begin(), files.end(), [](const File &a, const File &b) { return a.name < b.name; });
    return files;
}

} // namespace recipes
