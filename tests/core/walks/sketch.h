// The changes of the module sketch in the random walk: shapes, edits, rules and their labels, in turn on a sketch that chance picks,
// and changes of rules, of circles and of the origin at steps of their own.
#pragma once

#include "core/json.h"
#include "core/model.h"
#include "core/sketch/corners.h"

#include "walk.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <variant>

namespace walks {

// Whether a step after it works on a body. Chance gives such steps sizes that do not always fit, and the body then has no shape.
inline bool is_worked_on(const core::Model &model, const core::Feature &body) {
    const auto id = "\"" + body.id + "\"";
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->type != "sketch" && feature->id != body.id && json::write(json::Value{feature->params}).find(id) != std::string::npos)
                return true;
    return false;
}

// Whether a sketch has the line that the changes below work on. One without it, such as the round hole of a case, belongs to the walk that drew it.
inline bool has_line(const core::Feature &feature) {
    const auto entities = feature.type == "sketch" ? feature.params.find("entities") : feature.params.end();
    return entities != feature.params.end() && json::write(entities->second).find(R"("line-1")") != std::string::npos;
}

// The upper face of the first body that is as it was made as an attachment, or a plane when there is none.
inline std::string top_of_a_body(const core::Model &model) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->type == "extrude" && !is_worked_on(model, *feature))
                return R"({"face":{"feature":")" + feature->id + R"(","path":")" + feature->id + R"(/region(line-1,line-2,line-3,line-4)/end"}})";
    return R"({"plane":"front","offset":12})";
}

// Takes the rule away that keeps line-1 level, or hides its mark; gives the line one when it has none. A length that the line has
// measures only from then on, which no other rule stands in the way of.
inline std::string change_of_rule(const core::Feature &sketch, bool remove) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    if (const auto rules = sketch.params.find("constraints"); rules != sketch.params.end()) {
        for (const auto &rule : *rules->second.as<json::Array>())
            if (*rule.member("type")->as<std::string>() == "horizontal") {
                const auto named = feature + R"(,"rules":[)" + json::write(*rule.member("id")) + "]";
                return remove ? commands::make("remove_rules", named + "}") : commands::make("hide_rules", named + R"(,"hidden":true})");
            } else if (*rule.member("type")->as<std::string>() == "length" && remove) {
                return commands::make("place_label", feature + R"(,"rule":)" + json::write(*rule.member("id")) + R"(,"at":[3,-8]})");
            } else if (*rule.member("type")->as<std::string>() == "length") {
                return commands::make("change_rule", feature + R"(,"rule":)" + json::write(*rule.member("id")) + R"(,"measure":true})");
            }
    }
    return commands::make("add_rule", feature + R"(,"type":"horizontal","items":[{"entity":"line-1"}]})");
}

// Says the size of the last circle as its radius or its diameter; draws one when there is none.
inline std::string change_of_circle(const core::Feature &sketch, const std::string &length) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    if (const auto rules = sketch.params.find("constraints"); rules != sketch.params.end())
        for (const auto &rule : *rules->second.as<json::Array>())
            if (const auto type = *rule.member("type")->as<std::string>(); type == "diameter" || type == "radius")
                return commands::make("restate_rule", feature + R"(,"rule":)" + json::write(*rule.member("id")) + R"(,"type":")" + (type == "radius" ? "diameter" : "radius") + "\"}");
    return commands::make("draw_shape", feature + R"(,"shape":"circle","points":[[0,0],[9,7]],"values":[)" + length + "]}");
}

// Rounds or chamfers the corners of a closed outline of lines, in turn; draws a rectangle when the sketch has none.
inline std::string change_of_corners(const core::Feature &sketch, std::size_t number) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    const auto read = ::sketch::from_json(sketch.params);
    if (const auto *drawing = std::get_if<::sketch::Sketch>(&read))
        for (const auto &entity : drawing->entities)
            if (entity.kind == ::sketch::Kind::line && !entity.construction &&
                ::sketch::find_corners(*drawing, entity.id).outline == ::sketch::Outline::closed) {
                const std::string finish = number % 2 ? "chamfer" : "round";
                return commands::make("set_corners", feature + R"(,"entity":")" + entity.id + R"(","preset":"all","finish":")" + finish +
                                                         R"(","value":)" + std::to_string(1 + number % 3) + "}");
            }
    return commands::make("draw_shape", feature + R"(,"shape":"rectangle","points":[[200,200],[230,220]],"values":[30,20],"automatic":false})");
}

// Gives the first polygon of the sketch another number of sides, or turns it, in turn; draws a hexagon when the sketch has none (R-SKT-052).
inline std::string change_of_polygon(const core::Feature &sketch, std::size_t number) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    const auto read = ::sketch::from_json(sketch.params);
    if (const auto *drawing = std::get_if<::sketch::Sketch>(&read))
        for (const auto &polygon : drawing->polygons) {
            bool cornered = false; // a polygon whose corners are set keeps its sides
            for (const auto &shape : drawing->corners)
                for (const auto &corner : shape.corners)
                    cornered = cornered || std::find(polygon.sides.begin(), polygon.sides.end(), corner.in.entity) != polygon.sides.end();
            if (drawing->find(polygon.circle) && number % 3 == 1) // to an angle, or by half a corner (R-SKT-058)
                return commands::make("turn_polygon", feature + R"(,"entity":")" + polygon.circle + "\"" +
                                                          (number % 2 ? R"(,"angle":")" + std::to_string(number * 7 % 360) + "\"" : "") + "}");
            if (!cornered && drawing->find(polygon.circle))
                return commands::make("set_polygon_sides", feature + R"(,"entity":")" + polygon.circle + R"(","sides":)" +
                                                               std::to_string(3 + number % 6) + "}");
        }
    return commands::make("draw_shape", feature + R"(,"shape":"polygon","points":[[300,0],[315,0]],"sides":6,"automatic":false})");
}

inline std::string change_of_sketch(const core::Feature &sketch, std::size_t choice, const std::string &length, bool either, const std::string &top) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    switch (choice) {
    case 0: return commands::make("attach_sketch", feature + R"(,"attachment":)" + top + "}"); // a body that later commands change or delete
    case 1: return commands::make("draw_shape", feature + R"(,"shape":"circle","points":[[0,0],[)" + length + ",7]]}");
    case 2: return commands::make("edit_sketch", feature + R"(,"tool":"offset","entities":["line-1"],"size":)" + length + "}");
    case 3: return commands::make("set_construction", feature + R"(,"entities":["line-1"],"construction":)" + (either ? "true}" : "false}"));
    case 4: return commands::make("drag_sketch", feature + R"(,"entity":"line-1","at":"end","to":[)" + length + ",7]}");
    case 5: return commands::make("lock_position", feature + R"(,"items":[{"entity":"line-1"}]})");
    case 6: return change_of_circle(sketch, length);
    default: return change_of_rule(sketch, either);
    }
}

// Writes a text in the sketch, then other words, then deletes it, in turn.
inline std::string change_of_text(const core::Feature &sketch) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    const auto read = ::sketch::from_json(sketch.params);
    const auto *drawing = std::get_if<::sketch::Sketch>(&read);
    if (!drawing || drawing->texts.empty())
        return commands::make("add_sketch_text", feature + R"(,"words":"WEST","height":8,"at":[0,400]})");
    const auto text = feature + R"(,"text":")" + drawing->texts.front().line + "\"";
    return drawing->texts.front().words == "WEST" ? commands::make("edit_sketch_text", text + R"(,"words":"EAST","height":9})")
                                                  : commands::make("delete_sketch_text", text + "}");
}

// Repeats line-1 in a row, then gives the pattern another count and spacing, breaks its first copy out and takes it away, in turn (R-SKT-014).
inline std::string change_of_pattern(const core::Feature &sketch, std::size_t number) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    const auto read = ::sketch::from_json(sketch.params);
    const auto *drawing = std::get_if<::sketch::Sketch>(&read);
    if (!drawing || drawing->patterns.empty())
        return commands::make("add_sketch_pattern", feature + R"(,"entities":["line-1"],"count":3,"spacing":25,"angle":90})");
    const auto pattern = feature + R"(,"pattern":")" + drawing->patterns.front().id + "\"";
    if (number % 4 == 2)
        for (const auto &entity : drawing->entities)
            if (entity.copied)
                return commands::make("break_pattern_link", feature + R"(,"entity":")" + entity.id + "\"}");
    if (number % 4 == 3)
        return commands::make("delete_sketch_pattern", pattern + "}");
    return commands::make("change_sketch_pattern", pattern + R"(,"spacing":30,"count":)" + std::to_string(2 + number % 5) + "}");
}

// Sets the origin of the sketch, or puts it back.
inline std::string change_of_origin(const core::Feature &sketch) {
    return commands::make("set_origin", R"({"feature":")" + sketch.id + (sketch.params.count("origin") ? "\"}" : R"(","x":12,"y":7})"));
}

// The changes of the last sketch of the document, if there is one, at the steps `when` picks.
template <typename When, typename Change>
std::optional<std::string> of_sketches(const Step &step, When when, Change change) {
    std::optional<std::string> command;
    if (when(step.number))
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features)
                if (has_line(*feature))
                    command = change(*feature);
    return command;
}

inline Walk sketch() {
    Walk walk{.module = "sketch", .document = {}, .places = {}, .own = {}, .scheduled = {}, .waiting = {}};
    // The changes of sketches take turns: there are too few to leave each kind to chance.
    const auto turn = std::make_shared<std::size_t>(0);
    walk.own["sketch"] = [turn](const Step &step, const Part &part, const core::Feature &feature) -> std::optional<std::string> {
        if (!has_line(feature))
            return std::nullopt;
        return change_of_sketch(feature, (*turn)++ % 8, part.length, step.below(2) == 0, top_of_a_body(step.model));
    };
    // What chance could leave out comes now and then whatever it says: changes of rules, of circles and of the origin.
    walk.scheduled = {
        [](const Step &step) {
            return of_sketches(step, [](std::size_t number) { return number % 25 == 10; },
                               [&](const core::Feature &feature) { return change_of_rule(feature, step.number % 2 == 0); });
        },
        [](const Step &step) {
            return of_sketches(step, [](std::size_t number) { return number % 25 == 3; },
                               [](const core::Feature &feature) { return change_of_circle(feature, "12"); });
        },
        [](const Step &step) {
            return of_sketches(step, [](std::size_t number) { return number % 25 == 17; },
                               [&](const core::Feature &feature) { return change_of_corners(feature, step.number / 25); });
        },
        [](const Step &step) {
            return of_sketches(step, [](std::size_t number) { return number % 25 == 23; },
                               [&](const core::Feature &feature) { return change_of_polygon(feature, step.number / 25); });
        },
        [](const Step &step) {
            return of_sketches(step, [](std::size_t number) { return number % 25 == 13; },
                               [&](const core::Feature &feature) { return change_of_pattern(feature, step.number / 25); });
        },
        [](const Step &step) { return of_sketches(step, [](std::size_t number) { return number % 25 == 1; }, change_of_origin); },
        [](const Step &step) { return of_sketches(step, [](std::size_t number) { return number >= 105 && number <= 107; }, change_of_text); },
    };
    // What chance has left out by step 250 takes the place of a command of a type that came before.
    walk.waiting.emplace_back([](const Step &step, const std::string &chosen) -> std::optional<std::string> {
        const auto type_of = [](const std::string &command) { return *json::parse(command)->member("type")->as<std::string>(); };
        // The kinds of change_of_sketch() that always give the same command, in its order.
        static constexpr std::array<const char *, 6> TURNS = {"attach_sketch", "draw_shape", "edit_sketch", "set_construction", "drag_sketch", "lock_position"};
        static constexpr std::array<const char *, 5> OF_RULES = {"add_rule", "remove_rules", "hide_rules", "place_label", "change_rule"};
        const auto left_out = [&](const std::string &type) { return !step.types.count(type); };
        const auto missing = std::find_if(TURNS.begin(), TURNS.end(), left_out);
        if (step.number <= 250 || left_out(type_of(chosen)) || (missing == TURNS.end() && std::none_of(OF_RULES.begin(), OF_RULES.end(), left_out)))
            return std::nullopt;
        std::optional<std::string> command;
        for (const auto &part : step.model.parts)
            for (const auto &feature : part->features) {
                if (!has_line(*feature))
                    continue;
                if (missing != TURNS.end())
                    return change_of_sketch(*feature, static_cast<std::size_t>(missing - TURNS.begin()), "9", false, top_of_a_body(step.model));
                for (const bool remove : {true, false})
                    if (const auto rule = change_of_rule(*feature, remove); left_out(type_of(rule)))
                        return rule;
                if (const auto rule = change_of_rule(*feature, true); left_out("add_rule") && type_of(rule) == "remove_rules")
                    command = rule; // a rule taken away makes room for the one to add
            }
        return command;
    });
    return walk;
}

} // namespace walks
