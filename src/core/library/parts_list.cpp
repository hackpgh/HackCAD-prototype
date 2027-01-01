#include "core/library/parts_list.h"

#include "core/assembly/belt_drive.h"
#include "core/assembly/placings.h"
#include "core/at_once.h"
#include "core/bodies.h"
#include "core/csv.h"
#include "core/electronics/board_features.h"
#include "core/electronics/jumper.h"
#include "core/electronics/model_parts.h"
#include "core/electronics/wire_list.h"
#include "core/eval/model_footprints.h"
#include "core/eval/model_library.h"
#include "core/eval/model_steps.h"
#include "core/eval/plan.h"
#include "core/library/build.h"
#include "core/library/insert_commands.h"
#include "core/library/part.h"
#include "core/print/process.h"
#include "core/print/slots.h"
#include "core/stock/cut_list.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace core::library_commands {
namespace {

/** The groups of the list from the top down (R-ASM-010 C1), as files name the processes. */
constexpr std::array<std::string_view, 6> ORDER{"print", "cut", "laser", "cnc", "cast", "bought"};
/** The same as a member reads them in a file. */
constexpr std::array<const char *, 6> TITLES{"Print", "Cut", "Laser", "CNC", "Cast", "Buy"};

std::size_t rank(std::string_view process) { return static_cast<std::size_t>(std::ranges::find(ORDER, process) - ORDER.begin()); }

using Values = std::map<std::string, double, std::less<>>;

/** Whether two values are the same to a member who buys or cuts a part, in mm or degrees. */
bool same_value(double one, double other) {
    constexpr double SAME = 0.01;
    return std::abs(one - other) < SAME;
}

/** A line of the parts list. */
struct Line {
    std::string part, size, process;
    library::Settings given;       ///< The settings of the first part on the line, as worked out.
    std::optional<Values> shaping; ///< What the settings that shape the part are worth; nothing when that cannot be worked out.
    std::string name;
    json::Object changed;          ///< Those of `given` that shape the part and are not as its size has them.
    std::optional<double> length;  ///< That it is cut to, in mm.
    std::string shown;             ///< Its size as a member reads it.
    std::string material, supplier, note;
    bool belt = false;
    std::vector<std::string> bodies; ///< Each once.
    double count = 0;
};

/** How a setting that shapes a part was given: as it was typed when that is a size, else what it is worth. */
std::string setting_text(const library::Settings &given, const std::string &name, double value) {
    const auto typed = given.find(name);
    const bool size = typed != given.end() && !typed->second.empty() && typed->second.find_first_not_of("0123456789.-/ inmcft\"'") == std::string::npos;
    return name + " " + (size ? typed->second : stock::decimals(value));
}

/** Whether two parts are bought or cut alike, so that they are counted on one line (R-LIB-015 C6). */
bool alike(const Line &one, const Line &other) {
    if (std::tie(one.part, one.size, one.process) != std::tie(other.part, other.size, other.process))
        return false;
    if (!one.shaping || !other.shaping)
        return one.given == other.given;
    return std::equal(one.shaping->begin(), one.shaping->end(), other.shaping->begin(), other.shaping->end(),
                      [](const auto &a, const auto &b) { return a.first == b.first && same_value(a.second, b.second); });
}

/** The line of a part with these settings, none counted yet. */
Line line_of(const Model &model, const std::string &part, const std::string &size, const std::string &process, const library::Settings &given) {
    Line line;
    line.part = part;
    line.size = size;
    line.process = process;
    line.given = given;
    const auto kept = kept_part(model, part);
    line.name = kept ? (kept->bom.empty() ? kept->name : kept->bom) : part;
    line.shown = size;
    if (!kept)
        return line;
    line.supplier = kept->supplier;
    line.belt = std::ranges::find(kept->tags, "belt") != kept->tags.end();
    const auto worked_out = library::shape_values_of(*kept, size, given);
    const auto *values = std::get_if<Values>(&worked_out);
    if (!values)
        return line;
    line.shaping = *values;
    if (const auto length = values->find("length"); kept->process == "cut" && length != values->end())
        line.length = length->second;
    if (line.length)
        line.shown = stock::length_text(*line.length, model.units);
    if (given.empty())
        return line;
    const auto of_size = library::shape_values_of(*kept, size);
    const auto usual = std::holds_alternative<Values>(of_size) ? std::get<Values>(of_size) : Values();
    for (const auto &[name, value] : *values) {
        const auto before = usual.find(name);
        if (given.contains(name) && (before == usual.end() || !same_value(before->second, value))) {
            line.changed.emplace(name, value);
            if (!line.length || name != "length")
                line.shown += (line.shown.empty() ? "" : ", ") + setting_text(given, name, value);
        }
    }
    return line;
}

using assembly::Placings;

void add_once(std::vector<std::string> &all, const std::string &one) {
    if (std::ranges::find(all, one) == all.end())
        all.push_back(one);
}

/** What the project needs (R-ASM-010). */
struct Needed {
    std::vector<Line> lines;
    std::vector<stock::Group> cuts;      ///< What is cut from each stock (C5): those of the library without the belts, too.
    std::vector<std::string> unfinished; ///< The names of parts without a shape.
    std::vector<std::string> forgotten;  ///< The names of bodies whose part is not placed.
};

/** The parts of the library with every copy, counted as they are placed. */
void take_library(const Model &model, const eval::Plan &plan, const Placings &placings, Needed &needed) {
    std::map<std::tuple<std::string, std::string, std::string, library::Settings>, std::size_t> seen; // the line of each, worked out once
    auto &lines = needed.lines;
    for (const auto &body : plan.bodies) {
        const auto *origin = eval::model_footprints::origin_of(plan, body);
        const auto copies = origin ? eval::model_footprints::copies_in(plan, body) : 0;
        if (copies == 0)
            continue;
        const auto of = [&](const char *name) { return eval::model_steps::reference(origin->steps.front(), name); };
        const auto part = of("part"), size = of("size"), made = of("process").empty() ? std::string(print::default_process(model)) : of("process");
        const auto process = of("as") != "footprint" ? print::process_of(model, plan, body) : of("bought") == "yes" ? "bought" : made;
        if (!print::counts(process, print::Output::parts_list))
            continue;
        if (placings.of(body.part) == 0) {
            if (placings.forgotten(body.part))
                add_once(needed.forgotten, body_name(model, body.id, body.name, body.part));
            continue;
        }
        const auto given = eval::model_library::settings_of(origin->steps.front());
        const auto [known, is_new] = seen.try_emplace({part, size, process, given}, 0);
        if (is_new) {
            auto line = line_of(model, part, size, process, given);
            const auto same = std::ranges::find_if(lines, [&](const Line &one) { return alike(one, line); });
            known->second = static_cast<std::size_t>(same - lines.begin());
            if (same == lines.end())
                lines.push_back(std::move(line));
        }
        auto &line = lines[known->second];
        line.count += static_cast<double>(copies * placings.of(body.part));
        add_once(line.bodies, body.id);
    }
}

/** A size with its unit once: the longest side first. */
std::string size_text(const stock::Sizes &size, Units units) {
    if (!(size.length > 0))
        return {};
    return stock::plain_length(size.length, units) + " × " + stock::plain_length(size.width, units) + " × " + stock::length_text(size.thickness, units);
}

/** What a member drew. Two bodies are one line when they have one name, one size and one stock. */
void take_drawn(const Model &model, const Placings &placings, const std::function<bool()> &stop, Needed &needed) {
    struct Known {
        std::string process, name, stock;
        stock::Sizes size;
        std::size_t line;
    };
    std::vector<Known> known;
    const auto drawn = stock::drawn_parts(model, stop);
    needed.unfinished = drawn.unfinished;
    for (const auto &piece : drawn.all) {
        const auto count = placings.of(piece.part);
        if (count == 0) {
            if (placings.forgotten(piece.part))
                add_once(needed.forgotten, piece.name);
            std::erase(needed.unfinished, piece.name);
            continue;
        }
        const auto from = piece.stock ? piece.stock->name : piece.process == "print" ? print::filament_of(model, piece.body) : std::string();
        auto same = std::ranges::find_if(known, [&](const Known &one) {
            return one.process == piece.process && one.name == piece.name && one.stock == from && stock::same_size(one.size, piece.size);
        });
        if (same == known.end()) {
            Line line;
            line.name = piece.name;
            line.process = piece.process;
            line.shown = size_text(piece.size, model.units);
            line.material = from;
            line.note = piece.note;
            if (piece.process == "cut" && piece.size.length > 0)
                line.length = piece.size.length;
            same = known.insert(known.end(), {piece.process, piece.name, from, piece.size, needed.lines.size()});
            needed.lines.push_back(std::move(line));
        }
        auto &line = needed.lines[same->line];
        line.count += static_cast<double>(count);
        add_once(line.bodies, piece.body);
    }
}

/** Adds something bought that is no library part to the line of its like, with its name in the note. */
void add_bought(Needed &needed, Line line, double count) {
    const auto same = std::ranges::find_if(needed.lines, [&](const Line &one) { return one.part.empty() && one.name == line.name && one.shown == line.shown; });
    if (same == needed.lines.end()) {
        line.count = count;
        needed.lines.push_back(std::move(line));
        return;
    }
    same->count += count;
    same->note += ", " + line.note;
    same->bodies.insert(same->bodies.end(), line.bodies.begin(), line.bodies.end());
}

/** The belts of the belt drives, each as long as its pulleys stand (R-MOT-006 C10). */
void take_belts(const Model &model, Needed &needed) {
    for (const auto &belt : assembly::belts_of(model)) {
        Line line;
        line.name = belt.closed ? "GT2 belt, 6 mm wide, closed loop" : "GT2 belt, 6 mm wide";
        line.process = "bought";
        line.length = belt.length;
        line.shown = stock::length_text(std::round(belt.length * 10) / 10, model.units);
        line.belt = !belt.closed; // one that is closed is bought as it is
        line.note = belt.name;
        add_bought(needed, std::move(line), static_cast<double>(belt.count));
    }
}

/** The jumpers of the milled boards: wires by their length, and the 0 ohm resistors in place of wires (R-ELEC-018 C7), in place of the lines of their bodies. */
void take_jumpers(const Model &model, const Placings &placings, Needed &needed) {
    for (const auto &layout : model.layouts) {
        const auto *part = electronics::part_of_board(model, layout->id);
        const auto count = part ? placings.of(part->id) : 0;
        for (const auto &jumper : layout->board.jumpers) {
            if (count == 0)
                break;
            Line line;
            line.name = jumper.resistor ? "Resistor, 0 Ω" : "Jumper wire";
            line.process = "bought";
            line.shown = stock::decimals(electronics::steps_of(jumper) / 10.0) + " in";
            line.note = jumper.id;
            for (const auto &feature : part->features)
                if (electronics::belongs(*feature, "board_component", layout->id, jumper.id))
                    line.bodies.push_back(feature->id);
            std::erase_if(needed.lines, [&](const Line &one) { return !line.bodies.empty() && one.part.empty() && one.bodies == line.bodies; });
            add_bought(needed, std::move(line), static_cast<double>(count));
        }
    }
}

Needed needed_for(const Model &model, const std::function<bool()> &stop) {
    Needed needed;
    const Placings placings(model);
    take_library(model, eval::plan_of(model), placings, needed);
    take_drawn(model, placings, stop, needed);
    take_belts(model, needed);
    take_jumpers(model, placings, needed);
    std::ranges::stable_sort(needed.lines, [](const Line &one, const Line &other) {
        const auto first = std::tuple(rank(one.process), one.part.empty()), second = std::tuple(rank(other.process), other.part.empty());
        return std::tie(first, one.part, one.size, one.shaping) < std::tie(second, other.part, other.size, other.shaping);
    });
    if (stop())
        return needed;
    auto pieces = stock::pieces_of(model).all;
    std::erase_if(pieces, [&](const stock::Piece &piece) {
        return std::ranges::any_of(needed.lines, [&](const Line &line) { return line.belt && std::ranges::find(line.bodies, piece.body) != line.bodies.end(); });
    });
    needed.cuts = stock::grouped(pieces);
    return needed;
}

json::Value texts(const std::vector<std::string> &all) {
    json::Array list;
    for (const auto &one : all)
        list.push_back({one});
    return {std::move(list)};
}

/** What is bought of a belt that is `length` long. */
json::Value to_buy(const Line &line, Units units) {
    const auto buy = length_to_buy(*line.length);
    return {json::Object{{"length", {buy}}, {"shown", {stock::length_text(buy, units)}}, {"spare", {(SPARE - 1) * 100}}}};
}

/** The wires that no board makes, by colour (R-ELEC-031 C6). */
struct Wires {
    std::vector<electronics::WireStock> stock;
    std::vector<std::pair<std::string, double>> cables; ///< Each cable by its name with the length to buy, 0 while it is not known (R-ELEC-037).
    std::vector<electronics::ChainReport> chains;       ///< Only those that can be had.
    std::vector<std::string> once; ///< The names of parts that are placed more than once: the circuit has each only once, and so its wires.
};

Wires wires_of(const Model &model, const std::function<bool()> &stop) {
    if (!model.netlist)
        return {};
    const auto list = electronics::wire_list(model, stop);
    Wires wires{.stock = electronics::wire_stock(*list), .cables = {}, .chains = {}, .once = {}};
    for (const auto &one : list->cables.cables)
        wires.cables.emplace_back(one.cable.name, one.placed ? electronics::with_spare(one.length) : 0);
    std::ranges::copy_if(list->cables.chains, std::back_inserter(wires.chains), [](const auto &one) { return one.problem.empty(); });
    if (model.instances.empty())
        return wires;
    auto whole = model;
    electronics::adopt_parts(whole);
    electronics::PinPlaces places(whole);
    const Placings placings(model);
    std::set<std::string, std::less<>> wired;
    for (const auto &row : list->rows)
        for (const auto &pin : {row.from, row.to})
            if (const auto place = places.of(pin); place && placings.of(place->part) > 1)
                wired.insert(place->part);
    for (const auto &part : model.parts)
        if (wired.contains(part->id))
            wires.once.push_back(part->name);
    return wires;
}

/** What to buy of a wire or a cable, as a member reads it; empty when it has no length. Tenths of an inch, rounded up, as nobody cuts wire closer. */
std::string cut_text(double length, Units units) {
    if (!(length > 0))
        return {};
    constexpr double TENTH = 2.54, ROUNDING = 1e-6;
    return units == Units::mm ? stock::length_text(length, units) : stock::decimals(std::ceil(length / TENTH - ROUNDING) / 10) + " in";
}

std::string wire_note(const electronics::WireStock &wires) {
    return std::string(wires.length > 0 ? "10 % spare included" : "") + (wires.length > 0 && wires.unknown > 0 ? "; " : "") +
           (wires.unknown > 0 ? std::to_string(wires.unknown) + " without a length" : "");
}

json::Value read_csv(const Model &model, const json::Value & /*args*/, const std::function<bool()> &stop) { return {json::Object{{"text", {parts_list_csv(model, stop)}}}}; }

json::Value read_list(const Model &model, const json::Value & /*args*/, const std::function<bool()> &stop) { return parts_list(model, stop); }

} // namespace

double length_to_buy(double length) {
    constexpr double STEP = 50; // mm
    constexpr double ROUNDING = 1e-9; // what 5 % of a whole number may be off
    return std::ceil(length * SPARE / STEP - ROUNDING) * STEP;
}

json::Value parts_list(const Model &model, const std::function<bool()> &stop) {
    auto needed = needed_for(model, stop);
    json::Array list;
    for (auto &line : needed.lines) {
        json::Object row{{"part", {line.part}}, {"size", {line.size}}, {"name", {line.name}}, {"bought", {line.process == "bought"}},
                         {"process", {line.process}}, {"count", {line.count}}, {"shown", {line.shown}}, {"bodies", texts(line.bodies)}};
        if (line.length)
            row.emplace("length", *line.length);
        if (line.length && line.belt)
            row.emplace("buy", to_buy(line, model.units));
        if (!line.changed.empty())
            row.emplace("settings", json::Value{std::move(line.changed)});
        for (const auto &[name, text] : {std::pair("material", line.material), std::pair("supplier", line.supplier), std::pair("note", line.note)})
            if (!text.empty())
                row.emplace(name, json::Value{text});
        list.push_back({std::move(row)});
    }
    json::Array cuts;
    for (const auto &group : needed.cuts)
        for (const auto &row : group.rows)
            cuts.push_back({json::Object{{"stock", {group.stock ? group.stock->name : std::string()}},
                                         {"name", {row.name}},
                                         {"shown", {size_text(row.size, model.units)}},
                                         {"count", {static_cast<double>(row.count)}},
                                         {"note", {row.note}}}});
    json::Object result{{"rows", {std::move(list)}},
                        {"cuts", {std::move(cuts)}},
                        {"placed", {!model.instances.empty()}},
                        {"unfinished", texts(needed.unfinished)},
                        {"notPlaced", texts(needed.forgotten)}};
    const auto wires = wires_of(model, stop);
    const double spare = std::round((electronics::WIRE_SPARE - 1) * 100);
    json::Array colours;
    for (const auto &one : wires.stock)
        colours.push_back({json::Object{{"colour", {one.colour}},
                                        {"count", {static_cast<double>(one.count)}},
                                        {"unknown", {static_cast<double>(one.unknown)}},
                                        {"length", {one.length}},
                                        {"shown", {cut_text(one.length, model.units)}},
                                        {"spare", {spare}}}});
    if (!colours.empty())
        result.emplace("wires", json::Value{std::move(colours)});
    json::Array cables, chains;
    for (const auto &[name, length] : wires.cables)
        cables.push_back({json::Object{{"name", {name}}, {"length", {length}}, {"shown", {cut_text(length, model.units)}}, {"spare", {spare}}}});
    for (const auto &one : wires.chains)
        chains.push_back({json::Object{{"joint", {one.joint}},
                                       {"links", {static_cast<double>(one.chain.links)}},
                                       {"radius", {one.chain.radius}},
                                       {"length", {one.chain.length}},
                                       {"shown", {cut_text(one.chain.length, model.units)}}}});
    if (!cables.empty())
        result.emplace("cables", json::Value{std::move(cables)});
    if (!chains.empty())
        result.emplace("chains", json::Value{std::move(chains)});
    if (!wires.once.empty())
        result.emplace("wiredOnce", texts(wires.once));
    return {std::move(result)};
}

std::string parts_list_csv(const Model &model, const std::function<bool()> &stop) {
    const bool metric = model.units == Units::mm;
    auto text = csv::line({"Process", "Quantity", "Name", "Size", metric ? "Cut length (mm)" : "Cut length (in)", "Material", "Supplier part", "Length to buy", "Notes"});
    for (const auto &line : needed_for(model, stop).lines) {
        constexpr double INCH = 25.4;
        const auto group = rank(line.process);
        text += csv::line({group < TITLES.size() ? TITLES[group] : csv::field(line.process), stock::decimals(line.count), csv::field(line.name), csv::field(line.shown),
                           line.length ? stock::decimals(metric ? *line.length : *line.length / INCH) : std::string(), csv::field(line.material), csv::field(line.supplier),
                           line.length && line.belt ? csv::field(stock::length_text(length_to_buy(*line.length), model.units)) : std::string(), csv::field(line.note)});
    }
    const auto wires = wires_of(model, stop);
    for (const auto &one : wires.stock) {
        auto name = one.colour + " wire";
        name.front() = static_cast<char>(std::toupper(static_cast<unsigned char>(name.front())));
        text += csv::line({TITLES.back(), std::to_string(one.count), csv::field(name), "", "", "", "", csv::field(cut_text(one.length, model.units)), csv::field(wire_note(one))});
    }
    for (const auto &[name, length] : wires.cables)
        text += csv::line({TITLES.back(), "1", csv::field(name), "", "", "", "", csv::field(cut_text(length, model.units)), csv::field(length > 0 ? "10 % spare included; its wires are counted above" : "without a length")});
    for (const auto &one : wires.chains)
        text += csv::line({TITLES.back(), "1", csv::field("Cable chain for " + one.joint), "", "", "", "", csv::field(cut_text(one.chain.length, model.units)),
                           csv::field(std::to_string(one.chain.links) + " links of 10 mm; bend radius " + stock::length_text(one.chain.radius, model.units) + " or more")});
    return text;
}

std::vector<NamedView> parts_list_views() { return {{"parts_list", &at_once<&read_list>}, {"parts_list_csv", &at_once<&read_csv>}}; }

std::vector<ApartView> parts_list_apart_views() { return {{"parts_list", &read_list}, {"parts_list_csv", &read_csv}}; }

} // namespace core::library_commands
