/**
 * @file
 * The views of the wiring list and the pin map (SCR-ELEC-06, SCR-ELEC-07): `wiring_list`, `pin_map`, `presets`, `pin_list_preview` and
 * `pin_header`. A part that stands in the model is a part of the circuit, so each works on a copy with those (adopt_parts()).
 */
#include "core/at_once.h"
#include "core/electronics/board_json.h"
#include "core/electronics/boards.h"
#include "core/electronics/model_parts.h"
#include "core/electronics/pin_assign.h"
#include "core/electronics/pin_list.h"
#include "core/electronics/pin_names.h"
#include "core/electronics/pins.h"
#include "core/electronics/presets.h"
#include "core/electronics/spoken.h"
#include "core/electronics/wire_list.h"
#include "core/json_fields.h"
#include "core/session.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::text_of;
using Stop = std::function<bool()>;

/** The model with its parts in the circuit, which is there then, if only an empty one. */
Model with_parts(Model model) {
    adopt_parts(model);
    if (!model.netlist)
        model.netlist = std::make_shared<const Netlist>();
    return model;
}

std::string said_pin(const PinBook &book, const std::string &pin) { return std::string(designator_of(pin)) + " " + book.label(pin); }

json::Value coordinates(const kernel::Vec3 &at) { return {json::Array{{at.x}, {at.y}, {at.z}}}; }

json::Value line_json(const std::vector<kernel::Vec3> &points) {
    json::Array result;
    for (const auto &at : points)
        result.push_back(coordinates(at));
    return {std::move(result)};
}

/** Every pin with its two places. */
json::Array placed_pins(const Model &model, const PinBook &book) {
    PinPlaces places(model);
    const auto stand = stances(model);
    json::Array pins;
    for (const auto &part : model.netlist->parts)
        for (const auto &one : part.pins) {
            const auto pin = part.designator + "." + one.number;
            const auto place = places.of(pin);
            pins.push_back({json::Object{{"pin", {pin}},
                                         {"label", {said_pin(book, pin)}},
                                         {"at", place ? coordinates(stand.of(*place)) : json::Value{json::Array()}},
                                         {"model_at", place ? coordinates(place->at) : json::Value{json::Array()}}}});
        }
    return pins;
}

json::Array cable_rows(const PinBook &book, const CablePlan &plan) {
    json::Array rows;
    for (const auto &one : plan.cables) {
        const auto &cable = one.cable;
        const auto *chain = plan.chain_of(cable.id);
        const bool bent = one.placed && std::isfinite(one.radius) && !(chain && chain->problem.empty());
        rows.push_back({json::Object{{"id", {cable.id}},
                                     {"name", {cable.name}},
                                     {"from", {cable.from}},
                                     {"to", {cable.to}},
                                     {"from_label", {said_pin(book, cable.from)}},
                                     {"to_label", {said_pin(book, cable.to)}},
                                     {"thickness", {cable.thickness}},
                                     {"bend", optional_json(cable.bend)},
                                     {"way", {cable.way}},
                                     {"points", line_json(cable.points)},
                                     {"length", optional_json(one.placed ? std::optional(one.length) : std::nullopt)},
                                     {"radius", optional_json(bent ? std::optional(one.radius) : std::nullopt)},
                                     {"joint", {one.joint}},
                                     {"line", line_json(one.points)},
                                     {"model_line", line_json(one.model_points)}}});
    }
    return rows;
}

/** Where a joint moves one end and nobody said how the cable travels (R-ELEC-037 C4). */
json::Array questions(const Model &model, const CablePlan &plan) {
    const Spoken spoken(model);
    json::Array all;
    const auto ask = [&](const std::string &cable, const std::string &from, const std::string &to, const std::string &mover, const std::string &joint) {
        all.push_back({json::Object{{"cable", {cable}}, {"from", {from}}, {"to", {to}}, {"moves", {spoken.name(mover)}}, {"joint", {joint}}}});
    };
    for (const auto &one : plan.cables)
        if (one.asks)
            ask(one.cable.id, one.cable.from, one.cable.to, one.mover, one.joint);
    for (const auto &one : plan.wires)
        ask({}, one.from, one.to, one.mover, one.joint);
    return all;
}

json::Array chain_rows(const CablePlan &plan) {
    json::Array rows;
    for (const auto &one : plan.chains)
        rows.push_back({json::Object{{"joint", {one.joint}},
                                     {"travel", {one.travel}},
                                     {"radius", {one.chain.radius}},
                                     {"links", {double(one.chain.links)}},
                                     {"length", {one.chain.length}},
                                     {"cables", text_list(one.cables)},
                                     {"problem", {one.problem}}}});
    return rows;
}

json::Value read_list(const Model &before, const json::Value &, const Stop &stop) {
    const auto model = with_parts(before);
    const auto list = wire_list(before, stop); // not of the copy, so that a list that is known is found again
    const PinBook book(model);
    const auto cable_of = [&list](const WireRow &row) {
        const auto *cable = cable_with(list->cables, row.from, row.to);
        return cable ? cable->cable.id : std::string();
    };
    json::Array rows;
    for (const auto &row : list->rows) {
        const auto *net = net_of(*model.netlist, row.from);
        rows.push_back({json::Object{{"from", {row.from}},
                                     {"to", {row.to}},
                                     {"from_label", {said_pin(book, row.from)}},
                                     {"to_label", {said_pin(book, row.to)}},
                                     {"net", {row.net}},
                                     {"net_name", {net ? shown_name(*net) : std::string()}},
                                     {"colour", {row.colour}},
                                     {"cable", {cable_of(row)}},
                                     {"drawn", {row.drawn}},
                                     {"typed", {row.typed}},
                                     {"length", optional_json(row.length)},
                                     {"with_spare", optional_json(row.spare())},
                                     {"how", {row.how}},
                                     {"open_ended", text_list(row.open_ended)},
                                     {"points", line_json(row.points)},
                                     {"model_points", line_json(row.model_points)}}});
    }
    return {json::Object{{"rows", {std::move(rows)}},
                         {"cables", {cable_rows(book, list->cables)}},
                         {"questions", {questions(model, list->cables)}},
                         {"chains", {chain_rows(list->cables)}},
                         {"pins", {placed_pins(model, book)}},
                         {"length", {list->length}},
                         {"with_spare", {list->spare}},
                         {"unknown", {double(list->unknown)}},
                         {"to_route", {double(to_route(model))}}}};
}

/** The controller that is asked for, else the first one of the circuit; null when there is none. */
const Part *controller_of(const PinBook &book, const std::string &wanted) {
    const auto &parts = book.netlist().parts;
    const auto found = std::ranges::find_if(parts, [&](const Part &part) { return (wanted.empty() || part.designator == wanted) && book.is_controller(part); });
    return found == parts.end() ? nullptr : &*found;
}

json::Array controllers(const PinBook &book) {
    json::Array result;
    for (const auto &part : book.netlist().parts)
        if (book.is_controller(part))
            result.push_back({json::Object{{"designator", {part.designator}}, {"name", {book.library(part)->name}}}});
    return result;
}

/** Why what is on a pin of a controller cannot work there; empty when it can. */
std::string problem_on(const PinBook &book, const std::string &pin) {
    if (const auto *net = net_of(book.netlist(), pin))
        for (const auto &want : book.wants_on(*net))
            if (auto reason = book.unfit(pin, want))
                return *reason;
    return {};
}

json::Array pin_rows(const PinBook &book, const Part &controller, const std::vector<PinName> &names) {
    json::Array rows;
    for (const auto &one : controller.pins) {
        const auto pin = controller.designator + "." + one.number;
        const auto facts = book.facts(pin);
        const auto name = std::ranges::find(names, pin, &PinName::pin);
        const bool named = name != names.end();
        const auto *net = net_of(book.netlist(), pin);
        rows.push_back({json::Object{{"pin", {pin}},
                                     {"label", {book.label(pin)}},
                                     {"role", {one.role}},
                                     {"can", text_list(facts.can)},
                                     {"note", {facts.note}},
                                     {"reserved", {facts.reserved}},
                                     {"wired", {book.users_of(pin)}},
                                     {"net", {net ? shown_name(*net) : std::string()}},
                                     {"code", {facts.code}},
                                     {"name", {named ? name->name : std::string()}},
                                     {"named", {named && name->typed}},
                                     {"clash", {named && name->clash}},
                                     {"problem", {problem_on(book, pin)}}}});
    }
    return rows;
}

/** The pins of the other parts that go to a controller. */
json::Array part_rows(const PinBook &book) {
    json::Array rows;
    for (const auto &part : book.netlist().parts) {
        if (book.is_controller(part))
            continue;
        for (const auto &one : part.pins) {
            const auto pin = part.designator + "." + one.number;
            const auto needs = book.facts(pin).needs;
            if (needs.empty())
                continue;
            const auto on = book.controller_pin_of(pin);
            rows.push_back({json::Object{{"pin", {pin}}, {"said", {book.said(pin)}}, {"ability", {needs}}, {"on", {on}}, {"on_label", {on.empty() ? on : said_pin(book, on)}}}});
        }
    }
    return rows;
}

json::Value read_map(const Model &before, const json::Value &args, const Stop &) {
    const auto model = with_parts(before);
    const PinBook book(model);
    const auto *controller = controller_of(book, text_of(args, "controller"));
    json::Array rows, fitting;
    bool adc = false;
    std::string problem;
    if (controller) {
        const auto names = pin_names(book, *controller);
        rows = pin_rows(book, *controller, names);
        problem = header_problem(book, *controller, names).value_or("");
        const auto wants = book.wants_of(text_of(args, "pin"));
        std::vector<std::string> pins;
        if (!wants.empty())
            pins = book.fitting(*controller, wants.front().ability);
        // A pin with several wants behind it, such as two parts on one signal, has to do all of them.
        std::erase_if(pins, [&](const std::string &pin) { return std::ranges::any_of(wants, [&](const Want &want) { return book.unfit(pin, want).has_value(); }); });
        for (const auto &pin : pins)
            fitting.push_back({json::Object{{"pin", {pin}}, {"label", {book.label(pin)}}, {"note", {book.facts(pin).note}}}});
        adc = pins.empty() && wants.size() == 1 && wants.front().ability == "analog";
    }
    return {json::Object{{"controller", {controller ? controller->designator : std::string()}},
                         {"controllers", {controllers(book)}},
                         {"rows", {std::move(rows)}},
                         {"parts", {part_rows(book)}},
                         {"fitting", {std::move(fitting)}},
                         {"adc", {adc}},
                         {"header_problem", {std::move(problem)}},
                         {"to_route", {double(to_route(model))}}}};
}

json::Value read_presets(const Model &before, const json::Value &args, const Stop &) {
    const auto model = with_parts(before);
    const PinBook book(model);
    const auto *controller = controller_of(book, text_of(args, "controller"));
    json::Array rows;
    for (const auto &preset : presets()) {
        const bool fits = controller && preset.controllers.contains(controller->library);
        const auto lacks = fits ? missing_parts(book, preset, *controller) : std::vector<Missing>();
        json::Array missing;
        for (const auto &one : lacks) {
            const auto &kind = preset.kinds.find(one.kind)->second;
            missing.push_back({json::Object{{"library", {kind.library.front()}}, {"name", {kind.one}}, {"needed", {double(one.needed)}}, {"there", {double(one.there)}}}});
        }
        rows.push_back({json::Object{{"id", {preset.id}},
                                     {"name", {preset.name}},
                                     {"about", {preset.about}},
                                     {"controllers", {controllers_of(preset)}},
                                     {"fits", {fits}},
                                     {"missing", {std::move(missing)}},
                                     {"problem", {missing_words(preset, lacks)}}}});
    }
    return {json::Object{{"controller", {controller ? controller->designator : std::string()}}, {"presets", {std::move(rows)}}}};
}

json::Value read_pasted(const Model &before, const json::Value &args, const Stop &stop) {
    const auto model = with_parts(before);
    const auto list = read_pin_list(model, text_of(args, "text"), {}, stop);
    const PinBook book(model);
    const auto label = [&](const std::string &pin) { return pin.empty() ? pin : said_pin(book, pin); };
    json::Array lines;
    for (const auto &line : list.lines)
        lines.push_back({json::Object{{"number", {double(line.number)}},
                                      {"text", {line.text}},
                                      {"from", {label(line.from)}},
                                      {"to", {label(line.to)}},
                                      {"net", {line.net}},
                                      {"good", {line.reason.empty()}},
                                      {"reason", {line.reason}}}});
    return {json::Object{{"lines", {std::move(lines)}}, {"problem", {list.problem}}}};
}

/** Not read apart: it needs the name of the project, which its model does not have. */
json::Value read_header(const Session &session, const json::Value &args) {
    const auto model = with_parts(*session.document().snapshot());
    const PinBook book(model);
    const auto *controller = controller_of(book, text_of(args, "controller"));
    std::string text, problem = "Place a controller first, for example an ESP32 DevKit.";
    if (controller) {
        auto header = pin_header(book, *controller, session.name());
        if (const auto *refused = std::get_if<Refusal>(&header))
            problem = refused->reason;
        else {
            text = std::get<std::string>(std::move(header));
            problem.clear();
        }
    }
    return {json::Object{{"file", {header_file(session.name())}}, {"text", {std::move(text)}}, {"problem", {std::move(problem)}}}};
}

} // namespace

std::vector<NamedView> wiring_views() {
    return {{"wiring_list", &at_once<&read_list>},
            {"pin_map", &at_once<&read_map>},
            {"presets", &at_once<&read_presets>},
            {"pin_list_preview", &at_once<&read_pasted>},
            {"pin_header", &read_header}};
}

std::vector<ApartView> wiring_apart_views() {
    return {{"wiring_list", &read_list}, {"pin_map", &read_map}, {"presets", &read_presets}, {"pin_list_preview", &read_pasted}};
}

} // namespace core::electronics
