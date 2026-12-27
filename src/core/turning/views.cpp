/**
 * @file
 * The table of the views of the module `turning`, as JSON.
 */
#include "core/attach/attachment.h"
#include "core/bodies.h"
#include "core/eval/model_steps.h"
#include "core/eval/model_turning.h"
#include "core/session.h"
#include "core/sketch/sketch.h"
#include "core/stock/library.h"
#include "core/turning/profile.h"
#include "core/turning/template.h"
#include "core/turning/turning.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace turning {
namespace {

using core::Model;
using eval::model_steps::numbers;
using eval::model_turning::Blank;

json::Value problem(const std::string &why) { return {json::Object{{"problem", {why}}}}; }

json::Value texts(const std::vector<std::string> &all) {
    json::Array list;
    for (const auto &one : all)
        list.push_back({one});
    return {std::move(list)};
}

/** A profile with the blank it is on. */
struct Drawn {
    sketch::Sketch sketch;
    std::string body;
    Room room;
};

std::variant<Drawn, std::string> drawn(const Model &model, const std::string &id) {
    const auto feature = core::attach::feature_of(model, id);
    if (!feature || !core::attach::is_turning(*feature))
        return id + " is no turning profile.";
    const auto &attachment = feature->params.at("attachment");
    const auto &body = *attachment.member("blank")->as<std::string>();
    const auto blank = eval::model_turning::blank_of(eval::plan_of(core::attach::before_sketch(model, *feature), body), body,
                                                     *attachment.member("facing")->as<std::string>());
    if (const auto *why = std::get_if<std::string>(&blank))
        return *why;
    auto read = sketch::from_json(feature->params);
    if (const auto *why = std::get_if<std::string>(&read))
        return *why;
    const auto &there = std::get<Blank>(blank);
    return Drawn{std::get<sketch::Sketch>(std::move(read)), body, {there.side, there.length, model.units}};
}

/** A length without its unit, which a table and marks as wide as a finger have in their heading. */
json::Value bare(double length, core::Units units) {
    auto shown = *stock::shown_length(length, units).as<json::Object>();
    for (auto &[name, text] : shown) {
        const auto &whole = *text.as<std::string>();
        text = json::Value{whole.substr(0, whole.rfind(' '))};
    }
    return {std::move(shown)};
}

json::Value stations_json(const std::vector<Station> &all, core::Units units) {
    json::Array list;
    for (const auto &station : all)
        list.push_back({json::Object{{"fromTop", {station.from_top}},
                                     {"diameter", {station.diameter}},
                                     {"fromTopText", bare(station.from_top, units)},
                                     {"diameterText", bare(station.diameter, units)}}});
    return {std::move(list)};
}

/** The step that turns a body, and the profile it takes; null when the part is not turned. */
const eval::Step *turning_in(const eval::Body &body) {
    const auto step = std::ranges::find(body.steps, std::string(eval::model_turning::TYPE), &eval::Step::type);
    return step == body.steps.end() ? nullptr : &*step;
}

// trace: R-WOOD-013.C6
json::Value read_turning(const core::Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto &id = *args.member("feature")->as<std::string>();
    const auto read = drawn(*model, id);
    if (const auto *why = std::get_if<std::string>(&read))
        return problem(*why);
    const auto &profile = std::get<Drawn>(read);
    json::Object result{{"body", {profile.body}},
                        {"side", {profile.room.side}},
                        {"length", {profile.room.length}},
                        {"stations", stations_json(stations(profile.sketch), model->units)}};
    std::optional<double> square;
    const auto plan = eval::plan_of(*model, profile.body);
    if (const auto *body = eval::body_in(plan, profile.body))
        if (const auto *step = turning_in(*body)) {
            result.emplace("step", json::Value{step->id});
            if (const double kept = eval::model_steps::value(*step, "square"); kept > 0)
                square = kept;
        }
    if (const auto *wanted = args.member("square"))
        square = *wanted->as<double>();
    if (square && !(*square > 0))
        square.reset();
    if (square)
        result.emplace("square", json::Value{*square});
    json::Array wrong;
    for (const auto &fault : faults(profile.sketch, profile.room, square)) {
        json::Array at;
        for (const auto &place : fault.at)
            at.push_back(numbers({place.x, place.y}));
        wrong.push_back({json::Object{{"kind", {fault.kind}},
                                      {"says", {fault.says}},
                                      {"entities", texts(fault.entities)},
                                      {"rules", texts(fault.rules)},
                                      {"at", {std::move(at)}}}});
    }
    result.emplace("ready", json::Value{wrong.empty()});
    result.emplace("faults", json::Value{std::move(wrong)});
    return {std::move(result)};
}

json::Value page_json(const Page &page) {
    json::Array marks, tags, tapes, rows;
    for (const auto &mark : page.marks) {
        json::Array all;
        for (const double number : mark.numbers)
            all.push_back({number});
        marks.push_back({json::Object{{"style", {mark.style}}, {"form", {mark.form}}, {"numbers", {std::move(all)}}}});
    }
    for (const auto &tag : page.tags)
        tags.push_back({json::Object{{"station", {double(tag.station)}}, {"at", numbers({tag.at.x, tag.at.y})}}});
    for (const auto &tape : page.tapes)
        tapes.push_back(numbers({tape.x, tape.y}));
    for (const auto &part : page.rows)
        rows.push_back({json::Object{{"at", numbers({part.at.x, part.at.y})}, {"first", {double(part.first)}}, {"count", {double(part.count)}}}});
    return {json::Object{{"from", {page.from}},
                         {"to", {page.to}},
                         {"marks", {std::move(marks)}},
                         {"tags", {std::move(tags)}},
                         {"tapes", {std::move(tapes)}},
                         {"rows", {std::move(rows)}}}};
}

/** How the lines of a template are drawn on paper; those along the axis as on a drawing sheet (R-DRW-002 C2). */
json::Value styles_json() {
    json::Object styles;
    for (const auto &[style, width] : {std::pair{"outline", 0.5}, {"square", 0.5}, {"station", 0.18}, {"cross", 0.25}, {"check", 0.35}})
        styles.emplace(style, json::Value{json::Object{{"width", {width}}}});
    styles.emplace("centre", json::Value{json::Object{{"width", {0.25}}, {"dash", {12.0}}, {"gap", {3.0}}, {"dot", {2.0}}}});
    return {std::move(styles)};
}

json::Value turning_template(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    const auto &id = *args.member("body")->as<std::string>();
    const auto plan = eval::plan_of(model, id);
    const auto *body = eval::body_in(plan, id);
    const auto *step = body ? turning_in(*body) : nullptr;
    if (!step)
        return problem("This part is not turned.");
    if (step->problem)
        return problem(step->problem->reason);
    const auto read = drawn(model, *core::attach::feature_of(model, step->id)->params.at("sketch").as<std::string>());
    if (const auto *why = std::get_if<std::string>(&read))
        return problem(*why);
    const auto &profile = std::get<Drawn>(read);
    const double square = eval::model_steps::value(*step, "square");
    const auto &size = *args.member("paper")->as<std::string>();
    const auto made = template_of(profile.sketch, profile.room, square > 0 ? std::optional(square) : std::nullopt, size);
    if (const auto *why = std::get_if<std::string>(&made))
        return problem(*why);
    const auto &drawing = std::get<Template>(made);
    json::Array pages;
    for (const auto &page : drawing.pages)
        pages.push_back(page_json(page));
    return {json::Object{{"name", {core::body_name(model, body->id, body->name, body->part)}},
                         {"size", {size}},
                         {"unit", {std::string(model.units == core::Units::mm ? "mm" : "in")}},
                         {"paper", {json::Object{{"width", {drawing.paper.x}}, {"height", {drawing.paper.y}}}}},
                         {"styles", styles_json()},
                         {"margin", {MARGIN}},
                         {"overlap", {OVERLAP}},
                         {"check", {json::Object{{"x", {drawing.square.x}},
                                                 {"y", {drawing.square.y}},
                                                 {"side", {drawing.check}},
                                                 {"text", {stock::length_text(drawing.check, model.units)}}}}},
                         {"rowHeight", {drawing.row_height}},
                         {"rowWidth", {drawing.row_width}},
                         {"stations", stations_json(drawing.stations, model.units)},
                         {"pages", {std::move(pages)}}}};
}

bool never() { return false; }

} // namespace

std::vector<core::NamedView> views() {
    return {{"turning", &read_turning},
            {"turning_template", [](const core::Session &session, const json::Value &args) { return turning_template(*session.document().snapshot(), args, &never); }}};
}

std::vector<core::ApartView> apart_views() { return {{"turning_template", &turning_template}}; }

} // namespace turning
