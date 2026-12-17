#include "core/sketch/corner_commands.h"

#include "core/params/expression.h"
#include "core/params/views.h"
#include "core/sketch/args.h"
#include "core/sketch/commands.h"
#include "core/sketch/corners.h"
#include "core/sketch/sizes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core {
namespace {

using sketch_args::Changed;
using sketch_args::Outcome;
using sketch_args::pair;
using sketch_args::problem;
using sketch_args::text;
using sketch_commands::Kept;

using Sets = std::vector<std::vector<std::size_t>>;

constexpr const char *FINISHES[] = {"round", "chamfer", "sharp"};

const char *name_of(sketch::Finish finish) { return FINISHES[static_cast<int>(finish)]; }

sketch::Finish finish_named(const std::string &name) {
    return name == "round" ? sketch::Finish::round : name == "chamfer" ? sketch::Finish::chamfer : sketch::Finish::sharp;
}

/** The feature with an ID and its part; null when there is none. */
std::pair<const Part *, const Feature *> place_of(const Model &model, const std::string &id) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->id == id)
                return {part.get(), feature.get()};
    return {nullptr, nullptr};
}

std::string letter_of(std::size_t index) {
    std::string out;
    for (auto left = index + 1; left > 0; left = (left - 1) / 26)
        out.insert(out.begin(), static_cast<char>('A' + (left - 1) % 26));
    return out;
}

bool before(const std::string &a, const std::string &b) { return a.size() != b.size() ? a.size() < b.size() : a < b; }

/** The corners of each group, the groups in the order of their first corner. */
Sets sets_of(const sketch::Corners &shape) {
    Sets sets;
    std::vector<std::string> letters;
    for (std::size_t i = 0; i < shape.corners.size(); ++i) {
        const auto found = std::find(letters.begin(), letters.end(), shape.corners[i].group);
        if (found == letters.end()) {
            letters.push_back(shape.corners[i].group);
            sets.push_back({i});
        } else {
            sets[static_cast<std::size_t>(found - letters.begin())].push_back(i);
        }
    }
    return sets;
}

/** The groups of a preset, clockwise from the top left corner; nothing when the shape does not have it. */
std::optional<Sets> preset_sets(const sketch::Sketch &sketch, const sketch::Corners &shape, const std::string &preset) {
    const auto offered = sketch::presets(sketch, shape);
    if (std::find(offered.begin(), offered.end(), preset) == offered.end())
        return std::nullopt;
    Sets sets;
    if (preset == "all") {
        sets.emplace_back();
        for (std::size_t i = 0; i < shape.corners.size(); ++i)
            sets.back().push_back(i);
    } else if (preset == "each") {
        for (std::size_t i = 0; i < shape.corners.size(); ++i)
            sets.push_back({i});
    } else if (preset == "top_bottom") {
        sets = {{0, 1}, {2, 3}};
    } else if (preset == "left_right") {
        sets = {{0, 3}, {1, 2}};
    } else {
        sets = {{0, 2}, {1, 3}};
    }
    return sets;
}

/**
 * Groups the corners anew. A letter stays with the group that has the first corner it had, with its finish, size and dimension;
 * the other groups take the next free letters and what the group of their first corner had, with a dimension of their own.
 */
void regroup(sketch::Corners &shape, const Sets &sets, sketch::Sketch &base, const json::Object &formulas, Kept &kept) {
    const auto old = shape;
    std::vector<std::optional<sketch::CornerGroup>> made(sets.size());
    const auto set_with = [&](std::size_t corner) {
        for (std::size_t k = 0; k < sets.size(); ++k)
            if (std::find(sets[k].begin(), sets[k].end(), corner) != sets[k].end())
                return k;
        return sets.size();
    };
    std::set<std::string> used;
    for (const auto &group : old.groups) {
        const auto first = std::find_if(old.corners.begin(), old.corners.end(), [&](const auto &corner) { return corner.group == group.letter; });
        if (first == old.corners.end())
            continue;
        const auto k = set_with(static_cast<std::size_t>(first - old.corners.begin()));
        if (k < sets.size() && !made[k]) {
            made[k] = group;
            used.insert(group.letter);
        }
    }
    std::size_t next = 0;
    for (std::size_t k = 0; k < sets.size(); ++k) {
        if (made[k])
            continue;
        auto group = *sketch::group_of(old, old.corners[sets[k].front()].group);
        while (used.contains(letter_of(next)))
            ++next;
        group.letter = letter_of(next);
        used.insert(group.letter);
        if (!group.rule.empty()) {
            const auto formula = formulas.find(group.rule);
            group.rule = sketch::new_rule(base);
            if (formula != formulas.end())
                kept[group.rule] = formula->second;
        }
        made[k] = std::move(group);
    }
    shape.groups.clear();
    for (std::size_t k = 0; k < sets.size(); ++k) {
        for (const auto corner : sets[k])
            shape.corners[corner].group = made[k]->letter;
        shape.groups.push_back(*made[k]);
    }
    std::sort(shape.groups.begin(), shape.groups.end(), [](const auto &a, const auto &b) { return before(a.letter, b.letter); });
}

sketch::CornerGroup *group_in(sketch::Corners &shape, const std::string &letter) {
    const auto found = std::find_if(shape.groups.begin(), shape.groups.end(), [&](const auto &group) { return group.letter == letter; });
    return found == shape.groups.end() ? nullptr : &*found;
}

std::optional<std::size_t> index_of(const json::Value &value, std::size_t count) {
    const double number = *value.as<double>();
    if (number < 0 || number != std::floor(number) || number >= static_cast<double>(count))
        return std::nullopt;
    return static_cast<std::size_t>(number);
}

/** Why a shape has no corners to set. */
std::string no_corners(sketch::Outline outline) {
    return outline == sketch::Outline::open ? "Close this outline to set its corners" : "Pick a line of a closed shape to set its corners";
}

/** The shape with the change that the arguments ask for; the refusal when it cannot be made. */
std::variant<sketch::Corners, Refusal> changed(const sketch_commands::Worked &work, sketch::Sketch &base, sketch::Corners shape,
                                               Kept &kept) {
    const auto &args = work.args;
    const auto [part, feature] = place_of(work.model, text(args, "feature"));
    const auto &formulas = feature->formulas;
    const auto count = shape.corners.size();
    std::vector<std::string> sized; // the groups that get the value
    if (const auto *preset = args.member("preset")) {
        const auto sets = preset_sets(base, shape, *preset->as<std::string>());
        if (!sets)
            return Refusal{"This shape doesn't have the corners for that; it has " + std::to_string(count) + " corners"};
        regroup(shape, *sets, base, formulas, kept);
        for (const auto &group : shape.groups)
            sized.push_back(group.letter);
    } else if (const auto *own = args.member("own")) {
        const auto corner = index_of(*own, count);
        if (!corner)
            return Refusal{"This shape has no such corner"};
        auto sets = sets_of(shape);
        for (auto &set : sets)
            std::erase(set, *corner);
        std::erase_if(sets, [](const auto &set) { return set.empty(); });
        sets.push_back({*corner});
        regroup(shape, sets, base, formulas, kept);
    } else if (const auto *join = args.member("join")) {
        std::vector<std::size_t> corners;
        for (const auto &value : *join->as<json::Array>()) {
            const auto corner = index_of(value, count);
            if (!corner)
                return Refusal{"This shape has no such corner"};
            corners.push_back(*corner);
        }
        const auto letter = shape.corners[corners.front()].group;
        for (const auto corner : corners)
            shape.corners[corner].group = letter;
        regroup(shape, sets_of(shape), base, formulas, kept);
    } else if (const auto *corner = args.member("corner")) {
        const auto index = index_of(*corner, count);
        const auto *to = args.member("to");
        if (!index || !to || !sketch::group_of(shape, *to->as<std::string>()))
            return Refusal{"Say which corner goes into which group"};
        shape.corners[*index].group = *to->as<std::string>();
        regroup(shape, sets_of(shape), base, formulas, kept);
    } else if (const auto *letter = args.member("group")) {
        if (!sketch::group_of(shape, *letter->as<std::string>()))
            return Refusal{"This shape has no group " + *letter->as<std::string>()};
        sized.push_back(*letter->as<std::string>());
        if (const auto *finish = args.member("finish")) {
            auto &group = *group_in(shape, sized.front());
            group.finish = finish_named(*finish->as<std::string>());
            group.largest.reset();
            if (group.finish != sketch::Finish::sharp && !(group.size > 0))
                return Refusal{"Give these corners a size first"};
        }
    } else {
        return Refusal{"Say what to change: a preset, a group, own or join"};
    }

    const auto *value = args.member("value");
    if (value && sized.empty())
        return Refusal{"A size goes with a preset or a group"};
    if (value) {
        const double size = *value->as<double>();
        if (size < 0)
            return Refusal{"A size has to be more than 0"};
        const auto formula = work.taken.find("value");
        for (const auto &letter : sized) {
            auto &group = *group_in(shape, letter);
            group.largest.reset();
            if (size == 0) {
                group.finish = sketch::Finish::sharp;
                continue;
            }
            group.size = size;
            if (group.finish == sketch::Finish::sharp)
                group.finish = sketch::Finish::round;
            if (group.rule.empty())
                group.rule = sketch::new_rule(base);
            kept[group.rule] = formula == work.taken.end() ? std::nullopt : std::optional(formula->second);
        }
    }
    const auto step = corner_step(display_of(work.model));
    for (const auto &letter : sized) {
        const auto &group = *sketch::group_of(shape, letter);
        if (const auto wrong = sketch::misfit(base, shape, letter, group.finish, group.size, step))
            return Refusal{sketch::largest_text(wrong->largest)};
    }
    return shape;
}

} // namespace

std::function<double(double)> corner_step(const Display &display) {
    const double step = display.units == Units::inch_fractions ? 25.4 / 32
                        : display.units == Units::inch_decimals ? 0.0254
                        : display.machining                     ? 0.001
                                                                : 0.01;
    return [step](double size) { return std::round(std::floor(size / step + 1e-9) * step * 1e9) / 1e9; };
}

namespace sketch_commands {

Outcome set_corners(const Model &before, const json::Value &args) {
    const auto ready = worked(before, args);
    if (const auto *refused = std::get_if<Refusal>(&ready))
        return *refused;
    const auto &work = std::get<Worked>(ready);
    Kept kept;
    return with_sketch(work.model, work.args, [&](const sketch::Sketch &was) -> Changed {
        kept.clear();
        const auto found = sketch::find_corners(was, text(work.args, "entity"));
        if (found.outline != sketch::Outline::closed)
            return Refusal{no_corners(found.outline)};
        auto base = was;
        auto shape = changed(work, base, found.shape, kept);
        if (auto *refused = std::get_if<Refusal>(&shape))
            return std::move(*refused);
        auto built = sketch::build_corners(base, std::get<sketch::Corners>(std::move(shape)), found.kept);
        if (auto *refused = std::get_if<sketch::Refused>(&built))
            return Refusal{refused->why};
        return std::get<sketch::Edited>(std::move(built)).sketch;
    }, &kept);
}

Changed with_corners(const sketch::Sketch &was, const std::function<Changed(const sketch::Sketch &)> &change, Changed made,
                     const std::function<double(double)> &step) {
    if (was.corners.empty())
        return made;
    if (auto *done = std::get_if<sketch::Sketch>(&made)) {
        const bool wrong = std::any_of(done->corners.begin(), done->corners.end(), [](const sketch::Corners &shape) {
            return std::any_of(shape.groups.begin(), shape.groups.end(), [](const auto &group) { return group.largest.has_value(); });
        });
        if (sketch::corners_fit(*done) && !wrong)
            return made;
        if (sketch::corners_fit(*done)) {
            auto refitted = sketch::refit_corners(*done, step);
            if (auto *again = std::get_if<sketch::Sketch>(&refitted))
                return std::move(*again);
            return made;
        }
    }
    const auto failed = [&]() -> Changed {
        if (std::holds_alternative<Refusal>(made))
            return made;
        return Refusal{"The corners leave no room for this"};
    };
    auto flat = sketch::flatten_corners(was);
    if (!std::holds_alternative<sketch::Sketch>(flat))
        return failed();
    auto again = change(std::get<sketch::Sketch>(flat));
    if (!std::holds_alternative<sketch::Sketch>(again))
        return failed();
    auto refitted = sketch::refit_corners(std::get<sketch::Sketch>(again), step);
    if (auto *done = std::get_if<sketch::Sketch>(&refitted))
        return std::move(*done);
    return failed();
}

std::optional<sketch::Sketch> resized_corners(const sketch::Sketch &sketch, const std::function<double(double)> &step) {
    if (sketch.corners.empty())
        return std::nullopt;
    auto sized = sketch;
    for (auto &shape : sized.corners)
        for (auto &group : shape.groups) {
            const auto rule = std::find_if(sized.constraints.begin(), sized.constraints.end(), [&](const auto &one) { return one.id == group.rule; });
            if (group.finish == sketch::Finish::sharp || rule == sized.constraints.end() || !rule->value)
                continue;
            if (std::abs(std::abs(*rule->value) - sketch::applied(group)) > 1e-9) {
                group.size = std::abs(*rule->value);
                group.largest.reset();
            }
        }
    auto flat = sketch::flatten_corners(sized);
    if (!std::holds_alternative<sketch::Sketch>(flat))
        return std::nullopt;
    auto refitted = sketch::refit_corners(std::get<sketch::Sketch>(flat), step);
    if (!std::holds_alternative<sketch::Sketch>(refitted))
        return std::nullopt;
    return std::get<sketch::Sketch>(std::move(refitted));
}

} // namespace sketch_commands

namespace sketch_views {

json::Value read_corners(const Session &session, const json::Value &given) {
    const auto ready = sketch_commands::worked(*session.document().snapshot(), given);
    if (const auto *refused = std::get_if<Refusal>(&ready))
        return problem(refused->reason);
    const auto &model = std::get<sketch_commands::Worked>(ready).model;
    const auto &args = std::get<sketch_commands::Worked>(ready).args;
    const auto read = sketch_commands::read(model, text(args, "feature"));
    if (const auto *refused = std::get_if<Refusal>(&read))
        return problem(refused->reason);
    const auto &sketch = std::get<sketch::Sketch>(read);
    const auto found = sketch::find_corners(sketch, text(args, "entity"));
    const char *states[] = {"none", "open", "closed"};
    json::Object out{{"state", {std::string(states[static_cast<int>(found.outline)])}}};
    if (found.outline != sketch::Outline::closed)
        return {std::move(out)};
    const auto &shape = found.shape;
    const auto names = sketch::corner_names(sketch, shape);
    const auto [part, feature] = place_of(model, text(args, "feature"));
    json::Array corners, groups, presets;
    for (std::size_t i = 0; i < shape.corners.size(); ++i) {
        const auto &corner = shape.corners[i];
        const auto &group = *sketch::group_of(shape, corner.group);
        json::Object one{{"name", {names[i]}}, {"letter", {corner.group}}, {"value", {sketch::applied(group)}},
                         {"point", pair(sketch::corner_place(sketch, corner))}};
        if (!corner.piece.empty())
            one.emplace("piece", corner.piece);
        corners.push_back({std::move(one)});
    }
    for (const auto &group : shape.groups) {
        json::Array members;
        for (std::size_t i = 0; i < shape.corners.size(); ++i)
            if (shape.corners[i].group == group.letter)
                members.push_back({static_cast<double>(i)});
        json::Object one{{"letter", {group.letter}}, {"finish", {std::string(name_of(group.finish))}}, {"value", {group.size}},
                         {"corners", {std::move(members)}}, {"where", {sketch::where(sketch, shape, group.letter)}}};
        if (!group.rule.empty()) {
            one.emplace("rule", group.rule);
            if (const auto formula = feature->formulas.find(group.rule); formula != feature->formulas.end())
                one.emplace("formula", params::shown_formula(model, formula->second, part->id, {params::Kind::length, group.size}));
        }
        if (group.largest) {
            one.emplace("error", sketch::largest_text(*group.largest));
            one.emplace("largest", *group.largest);
        }
        groups.push_back({std::move(one)});
    }
    for (const auto &preset : sketch::presets(sketch, shape))
        presets.push_back({preset});
    out.emplace("corners", std::move(corners));
    out.emplace("groups", std::move(groups));
    out.emplace("presets", std::move(presets));
    const auto *letter = args.member("group");
    const auto *value = args.member("value");
    if (letter && value && sketch::group_of(shape, *letter->as<std::string>())) {
        const auto &group = *sketch::group_of(shape, *letter->as<std::string>());
        const double size = *value->as<double>();
        const auto finish = group.finish == sketch::Finish::sharp ? sketch::Finish::round : group.finish;
        if (const auto wrong = sketch::misfit(sketch, shape, group.letter, finish, size, corner_step(display_of(model)))) {
            json::Array at, sides;
            for (const auto corner : wrong->corners)
                at.push_back({static_cast<double>(corner)});
            for (const auto &side : wrong->sides)
                sides.push_back({side});
            out.emplace("proposed", json::Object{{"error", {sketch::largest_text(wrong->largest)}},
                                                 {"largest", {wrong->largest}},
                                                 {"corners", {std::move(at)}},
                                                 {"sides", {std::move(sides)}}});
        }
    }
    return {std::move(out)};
}

} // namespace sketch_views
} // namespace core
