// How the recipes of the built-in library draw a part with the commands that people use, and write its file.
#pragma once

#include "recipes.h"

#include "core/document.h"
#include "core/json.h"
#include "core/model.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace recipes {

using json::Array;
using json::Object;
using json::Value;

/** A text value. */
inline Value text(const std::string &value) { return Value{value}; }

/** How a step goes, beyond its section and distance. */
struct Way {
    std::string operation = "new_body"; ///< Or `join` or `cut`, of the first body.
    bool reverse = false;               ///< Down, into the host.
    std::string offset = {};            ///< Where it starts, along the way it goes; empty for the seat.
    double taper = 0;
    std::string plane = "top"; ///< Or `right`, whose x and y are the part's y and z, or `front`, whose are its x and z.
};

/** A place on the plane of a section, in mm. */
using Place = std::array<double, 2>;
using Place3 = std::array<double, 3>;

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
    void disc(const std::string &diameter, const std::string &distance, const Way &way = {}) { disc_at({0, 0}, diameter, distance, way); }

    /** A round section about a place, extruded. */
    void disc_at(Place middle, const std::string &diameter, const std::string &distance, const Way &way = {}) {
        const auto sketch = new_sketch(way.plane);
        run("draw_shape",
            Object{{"feature", text(sketch)}, {"shape", text("circle")}, {"points", points(1, middle)}, {"values", Value{Array{text(diameter)}}}});
        extrude(sketch, "circle-1", distance, way);
    }

    /** A section with corners, given in their order, extruded. */
    void outline(const std::vector<Place> &corners, const std::string &distance, const Way &way = {}) {
        Array lines;
        const auto at = [&](std::size_t index) { return Value{Array{Value{corners[index][0]}, Value{corners[index][1]}}}; };
        for (std::size_t i = 0; i < corners.size(); ++i)
            lines.push_back(Value{Object{{"id", text("line-" + std::to_string(i + 1))}, {"kind", text("line")}, {"start", at(i)},
                                         {"end", at((i + 1) % corners.size())}}});
        const auto sketch = new_sketch(way.plane, std::move(lines));
        extrude(sketch, region_of(sketch), distance, way);
    }

    /** Does what the last `steps` steps did `count` times in all, each `spacing` after the last along x. */
    void repeat(int steps, const std::string &count, const std::string &spacing) {
        Array ids;
        for (int i = extrudes_ - steps + 1; i <= extrudes_; ++i)
            ids.push_back(text("extrude-" + std::to_string(i)));
        run("add_pattern", Object{{"part", text("part-1")}, {"items", text("steps")}, {"steps", Value{std::move(ids)}},
                                  {"kind", text("linear")}, {"direction1", Value{Array{Value{1.0}, Value{0.0}, Value{0.0}}}},
                                  {"count1", text(count)}, {"spacing1", text(spacing)}});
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

    static Value points(double radius, Place middle = {0, 0}) {
        return Value{Array{Value{Array{Value{middle[0]}, Value{middle[1]}}}, Value{Array{Value{middle[0] + radius}, Value{middle[1]}}}}};
    }

    std::string new_sketch(const std::string &plane = "top", Array entities = {}) {
        run("add_sketch", Object{{"part", text("part-1")},
                                 {"attachment", Value{Object{{"plane", text(plane)}, {"offset", Value{0.0}}}}},
                                 {"entities", Value{std::move(entities)}},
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
        ++extrudes_;
    }

    core::Document document_;
    int last_ = 0, sketches_ = 0, extrudes_ = 0;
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
    std::string process = {}; ///< `cut` for a part that is sawn to length; empty: bought.
    Object settings = {};     ///< Labels and limits of the open settings.
    Object counts = {};       ///< The settings that count what fits on a length.
    std::string top = {};     ///< `below`: its top is seen from below; empty: from above.
    std::optional<Object> mount = {}; ///< What holds it on a host (R-ASM-007).
    std::optional<Object> electronic = {}; ///< Its pins and its footprint on a circuit board (R-ELEC-008 C4).
    std::optional<Object> spring = {}; ///< The weight that it moves (R-MOT-015).
};

/** A cut of the footprint: a cylinder, or a cone from `diameter` at `top` to `diameter2` at the bottom. */
inline Value cut(const std::string &diameter, const std::string &depth, const std::string &diameter2 = "") {
    Object one{{"shape", text(diameter2.empty() ? "cylinder" : "cone")}, {"diameter", text(diameter)}, {"top", text("0 mm")}, {"depth", text(depth)}};
    if (!diameter2.empty())
        one["diameter2"] = text(diameter2);
    return Value{std::move(one)};
}

/** A cut that the host's printer or machine widens or narrows by its gap for a fit (R-LIB-006 C4). */
inline Value fitted(Value cut, const std::string &fit) {
    std::get<Object>(cut.content)["fit"] = text(fit);
    return cut;
}

/** A connector: where it is, numbers in mm or formulas, and the way it points. */
inline Value connector(const std::string &name, const std::string &kind, Array at, Place3 way) {
    return Value{Object{{"name", text(name)}, {"kind", text(kind)}, {"at", Value{std::move(at)}},
                        {"direction", Value{Array{Value{way[0]}, Value{way[1]}, Value{way[2]}}}}}};
}

/** The axis and the seat at the origin that every part has. */
inline Array axis_and_seat() {
    const Array origin{Value{0.0}, Value{0.0}, Value{0.0}};
    return {connector("axis", "axis", origin, {0, 0, -1}), connector("seat", "seat", origin, {0, 0, 1})};
}

/** The file of a part. */
inline File file(const Facts &facts, const Drawing &drawing) {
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
    Object metadata{{"source", text(facts.source)}, {"standard", text(facts.standard)}, {"tags", Value{std::move(tags)}},
                    {"bom", text(facts.bom)}, {"bought", Value{facts.process.empty()}}};
    if (!facts.process.empty())
        metadata["process"] = text(facts.process);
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
                 {"connectors", Value{facts.connectors.empty() ? axis_and_seat() : facts.connectors}},
                 {"footprint", Value{facts.footprint}},
                 {"metadata", Value{metadata}}};
    if (facts.machine)
        whole["machine"] = Value{*facts.machine};
    if (facts.mount)
        whole["mount"] = Value{*facts.mount};
    if (!facts.settings.empty())
        whole["settings"] = Value{facts.settings};
    if (!facts.counts.empty())
        whole["counts"] = Value{facts.counts};
    if (!facts.top.empty())
        whole["top"] = text(facts.top);
    if (facts.electronic)
        whole["electronic"] = Value{*facts.electronic};
    if (facts.spring)
        whole["spring"] = Value{*facts.spring};
    return {facts.id + ".json", json::write(Value{whole}) + "\n"};
}

/** A number with its unit, as a formula. */
inline std::string with_unit(double value, bool inch) {
    auto written = json::write(Value{value});
    return written + (inch ? " in" : " mm");
}

/** The parts of the shelf Router bases (recipes_routers.cpp). */
std::vector<File> router_plates();

/** The electronic parts, on the shelves Boards, Controls, Power and Components (recipes_electronics.cpp). */
std::vector<File> electronic_parts();

/** The electronic parts that are finished boards or are wired to one: controllers, drivers, a relay, a converter and a light strip. */
std::vector<File> electronic_modules();
/** Finished boards that a project only has to hold (R-ELEC-023, R-LIB-017). */
std::vector<File> electronic_boards();

/** What a machine has for safety, and what gives or takes its power: an emergency stop, a supply, a mill and a battery (recipes_safety.cpp). */
std::vector<File> safety_parts();

/** The parts of the shelves Motion and Profiles (recipes_motion.cpp). */
std::vector<File> motion_and_profiles();

} // namespace recipes
