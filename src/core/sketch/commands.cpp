#include "core/sketch/commands.h"

#include "core/attach/attachment.h"
#include "core/attach/outline.h"
#include "core/attach/overlays.h"
#include "core/attach/projection.h"
#include "core/sketch/args.h"
#include "core/sketch/corner_commands.h"
#include "core/sketch/dimension_commands.h"
#include "core/sketch/dimensions.h"
#include "core/sketch/edit.h"
#include "core/sketch/lock_position.h"
#include "core/sketch/measure.h"
#include "core/sketch/pattern.h"
#include "core/sketch/pattern_commands.h"
#include "core/sketch/polygon_turn.h"
#include "core/sketch/polygons.h"
#include "core/sketch/solver.h"
#include "core/sketch/text_commands.h"
#include "core/turning/profile.h"
#include "core/units.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::sketch_commands {
namespace {

using sketch_args::Changed;
using sketch_args::names_in;
using sketch_args::Outcome;
using sketch_args::point_of;
using sketch_args::spot_named;
using sketch_args::text;

/** The points of a list; the refusal when one of them is none. */
std::variant<std::vector<sketch::Vec>, Refusal> points_of(const json::Value &args) {
    std::vector<sketch::Vec> points;
    if (const auto *list = args.member("points"))
        for (const auto &value : *list->as<json::Array>()) {
            const auto point = point_of(value);
            if (!point)
                return Refusal{"`args.points` must be pairs of numbers, x and y"};
            points.push_back(*point);
        }
    return points;
}

/** One step of a drag of a point in a sketch; a drag sends its steps with one group, which is undone in one step. */
Outcome drag_sketch(const Model &before, const json::Value &args) {
    return with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        const auto to = point_of(*args.member("to"));
        if (!to)
            return Refusal{"`args.to` must be two numbers, x and y"};
        sketch::Drag drag(was, {text(args, "entity"), spot_named(args.member("at"))});
        auto step = drag.to(to->x, to->y);
        if (step.status != sketch::Status::solved)
            return Refusal{"The point cannot go there: " + step.reason};
        return std::move(step.sketch);
    });
}

/** Adds a shape with its rules. */
Outcome draw_shape(const Model &before, const json::Value &args) {
    return with_work(before, args, [&](const Worked &work, const sketch::Sketch &was, Kept &kept) -> Changed {
        const auto request = request_of(work.model, work.args);
        if (const auto *refused = std::get_if<Refusal>(&request))
            return *refused;
        auto drawn = sketch::draw(was, std::get<sketch::Request>(request));
        const auto *first = std::get_if<sketch::Drawn>(&drawn);
        if (first && first->missing) { // the edge that a typed distance is measured from
            const auto with = attach::project_side(work.model, text(work.args, "feature"), was, *first->missing);
            if (const auto *why = std::get_if<std::string>(&with))
                return Refusal{*why};
            drawn = sketch::draw(std::get<sketch::Sketch>(with), std::get<sketch::Request>(request));
        }
        if (const auto *why = std::get_if<std::string>(&drawn))
            return Refusal{*why};
        kept = work.kept(std::get<sketch::Drawn>(drawn));
        return std::move(std::get<sketch::Drawn>(drawn).sketch);
    });
}

/** Whether an edit takes the line of a text or draws on from it, which leaves the letters behind. */
bool changes_a_text(const sketch::Sketch &was, const sketch::Edited &made) {
    return std::any_of(was.texts.begin(), was.texts.end(), [&](const sketch::Text &text) {
        return was.find(text.line) && (!made.sketch.find(text.line) || std::find(made.entities.begin(), made.entities.end(), text.line) != made.entities.end());
    });
}

/** Changes what is drawn already. */
Outcome edit_sketch(const Model &before, const json::Value &args) {
    return with_work(before, args, [&](const Worked &work, const sketch::Sketch &was, Kept &kept) -> Changed {
        const auto ask = ask_of(work.args);
        if (const auto *refused = std::get_if<Refusal>(&ask))
            return *refused;
        auto made = sketch::edit(was, std::get<sketch::Ask>(ask));
        if (const auto *refused = std::get_if<sketch::Refused>(&made))
            return Refusal{refused->why};
        if (changes_a_text(was, std::get<sketch::Edited>(made)))
            return Refusal{"This tool doesn't work on a text. Select the text and press Delete to remove it."};
        kept = work.kept(was, std::get<sketch::Edited>(made));
        return std::move(std::get<sketch::Edited>(made).sketch);
    });
}

/** Makes entities construction geometry, or ordinary geometry again. */
Outcome set_construction(const Model &before, const json::Value &args) {
    return with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        auto changed = was;
        for (const auto &value : *args.member("entities")->as<json::Array>()) {
            const auto &id = *value.as<std::string>();
            const auto entity = std::find_if(changed.entities.begin(), changed.entities.end(),
                                             [&](const sketch::Entity &one) { return one.id == id; });
            if (entity == changed.entities.end())
                return Refusal{"`args.entities` names no entity of this sketch: " + id};
            if (entity->overlay)
                return Refusal{sketch::REFERENCE_STAYS};
            if (entity->copied)
                return Refusal{sketch::COPY_STAYS};
            if (sketch::text_at(was, id))
                return Refusal{"The line of a text stays a helper line."};
            entity->construction = *args.member("construction")->as<bool>();
        }
        return changed;
    });
}

/** Gives a rule to items, or another size to a dimension, as a member does. */
Outcome add_rule(const Model &before, const json::Value &args) {
    return with_work(before, args, [&](const Worked &work, const sketch::Sketch &was, Kept &kept) -> Changed {
        auto with = was;
        auto wish = wish_of(work.args, with);
        wish.ways = false; // a refusal says only why
        auto made = sketch::add_rule(with, wish, length_of(before));
        if (auto *clash = std::get_if<sketch::Clash>(&made))
            return Refusal{std::move(clash->why)};
        kept = work.kept(std::get<sketch::Ruled>(made), wish);
        return std::move(std::get<sketch::Ruled>(made).sketch);
    });
}

/** Puts shapes in place where they are (R-SKT-022). */
Outcome lock_position(const Model &before, const json::Value &args) {
    return with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        for (const auto &item : items_of(args))
            if (!was.find(item.entity))
                return Refusal{"`args.items` names no entity of this sketch: " + item.entity};
        auto made = sketch::lock_position(was, items_of(args));
        if (auto *why = std::get_if<std::string>(&made))
            return Refusal{std::move(*why)};
        return std::move(std::get<sketch::Sketch>(made));
    });
}

/** Sets the point that the sketch counts from, or puts it back to the plane's 0,0. Nothing drawn and no rule changes (R-SKT-056). */
Outcome set_origin(const Model &before, const json::Value &args) {
    return with_work(before, args, [&](const Worked &work, const sketch::Sketch &was, Kept &) -> Changed {
        const auto *x = work.args.member("x"), *y = work.args.member("y");
        if (!x != !y)
            return Refusal{"`args` needs both `x` and `y`, or neither"};
        auto changed = was;
        changed.origin.reset();
        if (x)
            changed.origin = {*x->as<double>(), *y->as<double>()};
        if (changed.origin == was.origin)
            return Refusal{"The origin is there already"};
        return changed;
    });
}

/** Takes rules out. */
Outcome remove_rules(const Model &before, const json::Value &args) {
    return with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        auto changed = was;
        if (const auto unknown = sketch::remove_rules(changed, names_in(args, "rules")))
            return Refusal{"`args.rules` names no rule of this sketch: " + *unknown};
        return changed;
    });
}

/** Hides the marks of rules, or shows them again. */
Outcome hide_rules(const Model &before, const json::Value &args) {
    return with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        auto changed = was;
        for (const auto &id : names_in(args, "rules")) {
            const auto rule = std::find_if(changed.constraints.begin(), changed.constraints.end(), [&](const sketch::Constraint &one) { return one.id == id; });
            if (rule == changed.constraints.end())
                return Refusal{"`args.rules` names no rule of this sketch: " + id};
            rule->hidden = *args.member("hidden")->as<bool>();
        }
        return changed;
    });
}

} // namespace

std::variant<Applied, Refusal> with_work(const Model &before, const json::Value &args,
                  const std::function<std::variant<sketch::Sketch, Refusal>(const Worked &, const sketch::Sketch &, Kept &)> &change) {
    const auto ready = worked(before, args);
    if (const auto *refused = std::get_if<Refusal>(&ready))
        return *refused;
    const auto &work = std::get<Worked>(ready);
    Kept kept;
    return with_sketch(work.model, work.args, [&](const sketch::Sketch &was) { return change(work, was, kept); }, &kept);
}

Feature with_drawing(const Feature &feature, const sketch::Sketch &drawing) {
    auto changed = feature;
    for (const char *only_sometimes : {"lastEntity", "lastConstraint", "corners", "polygons", "texts", "origin", "overlays", "lastOverlay", "patterns", "lastPattern"})
        changed.params.erase(only_sometimes);
    for (auto &[name, value] : sketch::to_json(drawing))
        changed.params.insert_or_assign(name, std::move(value));
    return changed;
}

Outcome with_sketch(const Model &before, const json::Value &args, const std::function<Changed(const sketch::Sketch &)> &change,
                    const Kept *kept) {
    const auto &id = text(args, "feature");
    auto was = read(before, id);
    if (auto *refused = std::get_if<Refusal>(&was))
        return std::move(*refused);
    auto made = with_corners(std::get<sketch::Sketch>(was), change, change(std::get<sketch::Sketch>(was)), corner_step(display_of(before)));
    if (auto *refused = std::get_if<Refusal>(&made))
        return std::move(*refused);
    if (const auto found = attach::feature_of(before, id); attach::is_turning(*found) && !turning::has_centre_line(std::get<sketch::Sketch>(made)))
        return Refusal{"The centre line is the axis of the blank: it stays."};
    if (auto why = sketch::settle_patterns(std::get<sketch::Sketch>(made)))
        return Refusal{std::move(*why)};
    sketch::measure(std::get<sketch::Sketch>(made)); // what only measures follows every change
    Applied result{before, {}};
    for (auto &part : result.model.parts)
        for (std::size_t i = 0; i < part->features.size(); ++i) {
            if (part->features[i]->id != id)
                continue;
            auto changed = *part;
            auto feature = with_drawing(*part->features[i], std::get<sketch::Sketch>(made));
            keep_formulas(feature, std::get<sketch::Sketch>(made), kept ? *kept : Kept{});
            changed.features[i] = std::make_shared<const Feature>(std::move(feature));
            result.name = changed.features[i]->name;
            part = std::make_shared<const Part>(std::move(changed));
            return result;
        }
    return result;
}

sketch::Length length_of(const Model &model) {
    return [display = display_of(model)](double size) { return show_length(size, display).text + (display.units == Units::mm ? " mm" : " in"); };
}

std::vector<sketch::Ref> items_of(const json::Value &args) {
    std::vector<sketch::Ref> items;
    for (const auto &item : *args.member("items")->as<json::Array>())
        items.push_back({text(item, "entity"), spot_named(item.member("at"))});
    return items;
}

sketch::Wish wish_of(const json::Value &args, sketch::Sketch &sketch) {
    sketch::Wish wish;
    if (const auto *rule = args.member("rule")) {
        wish.rule = *rule->as<std::string>();
    } else {
        wish.type = text(args, "type");
        wish.items = items_of(args);
        std::vector<sketch::Item> items;
        const auto &given = *args.member("items")->as<json::Array>();
        for (std::size_t i = 0; i < given.size(); ++i) {
            const auto *centre = given[i].member("centre");
            items.push_back({wish.items[i], centre && *centre->as<bool>()});
        }
        if (auto found = sketch::with_middles(sketch, items))
            wish.items = std::move(*found);
        else
            wish.type.clear(); // there is no such centre line, so nothing fits
    }
    if (const auto *value = args.member("value"))
        wish.value = *value->as<double>();
    if (args.member("remove"))
        wish.remove = names_in(args, "remove");
    if (const auto *measure = args.member("measure"))
        wish.measure = *measure->as<bool>();
    if (const auto *turned = args.member("turned"))
        wish.turned = static_cast<int>(*turned->as<double>());
    if (const auto *label = args.member("label"))
        if (const auto at = point_of(*label))
            wish.label = {at->x, at->y};
    return wish;
}

namespace {

/** Whether a shape is drawn with `across`: a slot right across the face of the sketch, which reads the edges of that face (R-SKT-030). */
bool across_a_face(const json::Value &args) { return args.member("across") != nullptr; }

} // namespace

std::vector<Command> commands() {
    return {{"add_rule", &add_rule},
            {"add_sketch_pattern", &add_sketch_pattern},
            {"add_sketch_text", &add_sketch_text},
            {"break_pattern_link", &break_pattern_link},
            {"change_rule", &add_rule},
            {"change_sketch_pattern", &change_sketch_pattern},
            {"delete_sketch_pattern", &delete_sketch_pattern},
            {"delete_sketch_text", &delete_sketch_text},
            {"drag_sketch", &drag_sketch},
            {"draw_shape", &draw_shape, &across_a_face},
            {"edit_sketch", &edit_sketch},
            {"edit_sketch_text", &edit_sketch_text},
            {"hide_rules", &hide_rules},
            {"lock_position", &lock_position},
            {"place_label", &place_label},
            {"remove_rules", &remove_rules},
            {"restate_rule", &restate_rule},
            {"set_construction", &set_construction},
            {"set_corners", &set_corners},
            {"set_origin", &set_origin},
            {"set_polygon_sides", &set_polygon_sides},
            {"turn_polygon", &turn_polygon}};
}

std::variant<sketch::Sketch, Refusal> read(const Model &model, const std::string &id) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (feature->id != id)
                continue;
            if (feature->type != "sketch")
                return Refusal{"`args.feature` is not a sketch: " + id};
            auto sketch = sketch::from_json(feature->params);
            if (const auto *why = std::get_if<std::string>(&sketch))
                return Refusal{"The sketch " + id + " cannot be read: " + *why};
            attach::name_parts(model, std::get<sketch::Sketch>(sketch));
            attach::name_overlays(model, std::get<sketch::Sketch>(sketch));
            return std::get<sketch::Sketch>(std::move(sketch));
        }
    return Refusal{"`args.feature` names no feature in this document: " + id};
}

std::variant<sketch::Request, Refusal> request_of(const Model &model, const json::Value &args) {
    sketch::Request request;
    request.shape = text(args, "shape");
    auto points = points_of(args);
    if (auto *refused = std::get_if<Refusal>(&points))
        return std::move(*refused);
    request.points = std::get<std::vector<sketch::Vec>>(std::move(points));
    if (const auto *values = args.member("values"))
        for (const auto &value : *values->as<json::Array>())
            request.values.push_back(value.as<double>() ? std::optional(*value.as<double>()) : std::nullopt);
    if (const auto *sides = args.member("sides"))
        request.sides = *sides->as<double>();
    if (const auto *clockwise = args.member("clockwise"))
        request.clockwise = *clockwise->as<bool>();
    if (const auto *from = args.member("from"))
        request.from = {text(*from, "entity"), spot_named(from->member("at"))};
    if (const auto *automatic = args.member("automatic"))
        request.automatic = *automatic->as<bool>();
    if (const auto *reach = args.member("reach"))
        request.reach = *reach->as<double>();
    if (const auto *outline = args.member("outline"); outline && *outline->as<bool>() && request.automatic)
        request.outline = attach::outline_of(model, text(args, "feature"), request.points, request.reach);
    if (const auto *across = args.member("across"); across && *across->as<bool>()) {
        request.across = true;
        request.outline.clear(); // it reaches to the edges of the face by itself
        if (const auto feature = attach::feature_of(model, text(args, "feature"))) {
            const auto face = attach::place_of(model, *feature).face;
            request.face = {face.width, face.height};
        }
    }
    return request;
}

std::variant<sketch::Ask, Refusal> ask_of(const json::Value &args) {
    sketch::Ask ask;
    ask.tool = text(args, "tool");
    auto points = points_of(args);
    if (auto *refused = std::get_if<Refusal>(&points))
        return std::move(*refused);
    ask.points = std::get<std::vector<sketch::Vec>>(std::move(points));
    if (const auto *entities = args.member("entities"))
        for (const auto &value : *entities->as<json::Array>())
            ask.entities.push_back(*value.as<std::string>());
    if (const auto *size = args.member("size"))
        ask.size = *size->as<double>();
    if (const auto *reach = args.member("reach"))
        ask.reach = *reach->as<double>();
    return ask;
}

} // namespace core::sketch_commands
