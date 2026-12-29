#include "core/sketch/pattern_commands.h"

#include "core/params/commands.h"
#include "core/params/edits.h"
#include "core/params/names.h"
#include "core/params/parameters.h"
#include "core/params/sizes.h"
#include "core/params/views.h"
#include "core/sketch/args.h"
#include "core/sketch/commands.h"
#include "core/sketch/curves.h"
#include "core/sketch/pattern.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace core {
namespace {

using sketch_args::Changed;
using sketch_args::text;
using sketch_commands::Kept;
using Field = sketch::Asked::Field;

/** The fields that take a formula, by the name of their argument, and what a refusal calls them. */
struct Named {
    const char *name;
    Field field;
    const char *said;
};
constexpr Named FIELDS[] = {{"count", Field::count, "The count "},
                            {"spacing", Field::spacing, "The spacing "},
                            {"count2", Field::count2, "The second count "},
                            {"spacing2", Field::spacing2, "The second spacing "},
                            {"total", Field::total, "The angle "}};

/** What the shapes take up. */
struct Extent {
    sketch::Vec low{INFINITY, INFINITY}, high{-INFINITY, -INFINITY};

    void take(sketch::Vec at) {
        low = {std::min(low.x, at.x), std::min(low.y, at.y)};
        high = {std::max(high.x, at.x), std::max(high.y, at.y)};
    }
};

Extent extent_of(const sketch::Sketch &sketch, const std::vector<std::string> &entities) {
    Extent all;
    for (const auto &id : entities) {
        const auto *entity = sketch.find(id);
        if (!entity)
            continue;
        if (entity->kind == sketch::Kind::point)
            all.take({entity->numbers[0], entity->numbers[1]});
        for (const auto &curve : sketch::curves_of(sketch, *entity)) {
            all.take(curve.at(curve.from));
            all.take(curve.at(curve.to));
            for (const auto &corner : curve.corners(curve.from, curve.to))
                all.take(corner);
        }
    }
    return all;
}

/** A spacing at which copies of something this wide do not touch: half as much again, in steps of 5 mm. */
double room_for(double width) { return width > 0 ? std::ceil(width * 1.5 / 5) * 5 : 10; }

/** A pattern as the tool starts it: three copies side by side, or six around the origin of the sketch. */
sketch::Pattern first_pattern(const sketch::Sketch &sketch, std::vector<std::string> originals, bool circular) {
    sketch::Pattern pattern;
    const auto box = extent_of(sketch, originals);
    pattern.originals = std::move(originals);
    pattern.circular = circular;
    pattern.first = {{}, 0, circular ? 6 : 3, room_for(box.high.x - box.low.x)};
    pattern.second = {{}, 90, 1, room_for(box.high.y - box.low.y)};
    pattern.about = sketch::origin_of(sketch);
    return pattern;
}

/** Whether a next copy lies exactly on what it is a copy of, as those of a circle do that are turned about its own centre. */
bool lies_on_original(const sketch::Sketch &sketch, const std::string &pattern) {
    const auto same = [&](const sketch::Entity &copy) {
        const auto &of = *sketch.find(copy.copied->of);
        for (std::size_t i = 0; i < of.numbers.size(); ++i)
            if (std::abs(of.numbers[i] - copy.numbers[i]) > 1e-6)
                return false;
        return !of.numbers.empty();
    };
    return std::any_of(sketch.entities.begin(), sketch.entities.end(),
                       [&](const sketch::Entity &one) {
                           return one.copied && one.copied->pattern == pattern && one.copied->place[0] + one.copied->place[1] == 1 && same(one);
                       });
}

/** The arguments with a number in each field, and the formulas they came from. */
struct Fields {
    Model model;
    json::Value args;
    std::vector<std::pair<Field, double>> values;
    std::vector<std::pair<Field, std::optional<json::Value>>> formulas; ///< Without a value after a plain number.
};

std::variant<Fields, Refusal> fields_of(const Model &before, const json::Value &args) {
    auto begun = params::begin(before, args);
    if (auto *refused = std::get_if<Refusal>(&begun))
        return std::move(*refused);
    auto &[model, plain] = std::get<params::Begun>(begun);
    Fields out{std::move(model), std::move(plain), {}, {}};
    const auto found = sketch_args::find_sketch(out.model, text(out.args, "feature"));
    if (!found.part)
        return Refusal{"`args.feature` names no sketch"};
    const params::Kinds kinds(*found.feature);
    for (const auto &[name, field, said] : FIELDS) {
        const auto *value = out.args.member(name);
        if (!value)
            continue;
        double number = 0;
        if (const auto *formula = value->as<std::string>()) {
            auto taken = params::take(out.model, found.part->id, *formula, kinds.of(sketch::key_of("pattern-1", field)), field == Field::spacing || field == Field::spacing2);
            if (auto *why = std::get_if<Refusal>(&taken))
                return why->reason.starts_with("must be") ? Refusal{said + why->reason} : std::move(*why);
            number = std::get<params::Taken>(taken).value;
            out.formulas.emplace_back(field, std::move(std::get<params::Taken>(taken).kept));
        } else {
            number = *value->as<double>();
            out.formulas.emplace_back(field, std::nullopt);
        }
        out.values.emplace_back(field, number);
    }
    return out;
}

/** Gives a pattern what the arguments say; the reason when a field cannot have its value. */
std::optional<Refusal> set(sketch::Pattern &pattern, const Fields &fields) {
    const auto &args = fields.args;
    for (const auto &[field, value] : fields.values)
        if (auto why = sketch::put(pattern, field, value)) {
            const auto *named = std::find_if(std::begin(FIELDS), std::end(FIELDS), [&](const Named &one) { return one.field == field; });
            return Refusal{named->said + *why};
        }
    for (const auto &[steps, line, angle] : {std::tuple{&pattern.first, "line", "angle"}, {&pattern.second, "line2", "angle2"}}) {
        if (const auto *degrees = args.member(angle)) {
            steps->angle = *degrees->as<double>();
            steps->line.clear();
        }
        if (args.member(line))
            steps->line = text(args, line);
    }
    if (const auto *about = args.member("about")) {
        const auto at = sketch_args::point_of(*about);
        if (!at)
            return Refusal{"`args.about` must be two numbers, x and y"};
        pattern.about = {at->x, at->y};
        pattern.centre = {};
    }
    if (const auto *centre = args.member("centre")) {
        pattern.centre = {text(*centre, "entity"), sketch_args::spot_named(centre->member("at"))};
    }
    return {};
}

/** Changes the sketch, and gives its pattern the formulas of the arguments. */
template <typename Change> std::variant<Applied, Refusal> with_fields(const Model &before, const json::Value &given, Change change) {
    auto read = fields_of(before, given);
    if (auto *refused = std::get_if<Refusal>(&read))
        return std::move(*refused);
    const auto &fields = std::get<Fields>(read);
    Kept kept;
    return sketch_commands::with_sketch(fields.model, fields.args, [&](const sketch::Sketch &was) -> Changed {
        std::string id;
        auto made = change(was, fields, id);
        if (auto *refused = std::get_if<Refusal>(&made))
            return std::move(*refused);
        if (lies_on_original(std::get<sketch::Sketch>(made), id))
            return Refusal{"Copies would lie exactly on their original. Choose another centre, or leave out what goes around the centre"};
        for (const auto &[field, formula] : fields.formulas)
            kept.insert_or_assign(sketch::key_of(id, field), formula);
        return std::move(std::get<sketch::Sketch>(made));
    }, &kept);
}

/** The sketch or the reason, as a command answers. */
Changed answer(std::variant<sketch::Sketch, std::string> made) {
    if (auto *why = std::get_if<std::string>(&made))
        return Refusal{std::move(*why)};
    return std::get<sketch::Sketch>(std::move(made));
}

} // namespace

namespace sketch_commands {

// trace: R-SKT-014.C2, C3, C4, C7
std::variant<Applied, Refusal> add_sketch_pattern(const Model &before, const json::Value &args) {
    return with_fields(before, args, [](const sketch::Sketch &was, const Fields &fields, std::string &id) -> Changed {
        const auto *circular = fields.args.member("circular");
        auto originals = sketch_args::names_in(fields.args, "entities");
        std::vector<std::string> once;
        for (auto &original : originals)
            if (std::find(once.begin(), once.end(), original) == once.end())
                once.push_back(std::move(original));
        auto pattern = first_pattern(was, std::move(once), circular && *circular->as<bool>());
        if (auto why = set(pattern, fields))
            return std::move(*why);
        auto made = answer(sketch::add_pattern(was, std::move(pattern)));
        if (const auto *sketch = std::get_if<sketch::Sketch>(&made))
            id = sketch->patterns.back().id;
        return made;
    });
}

std::variant<Applied, Refusal> change_sketch_pattern(const Model &before, const json::Value &args) {
    return with_fields(before, args, [](const sketch::Sketch &was, const Fields &fields, std::string &id) -> Changed {
        id = text(fields.args, "pattern");
        const auto *found = sketch::pattern_at(was, id);
        if (!found)
            return Refusal{"There is no pattern there"};
        auto pattern = *found;
        if (const auto *circular = fields.args.member("circular"); circular && *circular->as<bool>() != pattern.circular) {
            pattern.circular = !pattern.circular;
            if (pattern.circular && pattern.centre.entity.empty())
                pattern.about = sketch::origin_of(was);
        }
        if (auto why = set(pattern, fields))
            return std::move(*why);
        return answer(sketch::change_pattern(was, pattern));
    });
}

// trace: R-SKT-014.C8
std::variant<Applied, Refusal> break_pattern_link(const Model &before, const json::Value &args) {
    return with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        if (args.member("entity"))
            return answer(sketch::break_copy(was, text(args, "entity")));
        return answer(sketch::break_pattern(was, text(args, "pattern")));
    });
}

std::variant<Applied, Refusal> delete_sketch_pattern(const Model &before, const json::Value &args) {
    return with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed { return answer(sketch::remove_pattern(was, text(args, "pattern"))); });
}

} // namespace sketch_commands

namespace sketch_views {

// trace: R-SKT-014.C7
json::Array patterns_of(const Model &model, const Feature &feature, const std::string &part, const sketch::Sketch &sketch) {
    json::Array all;
    const params::Kinds kinds(feature);
    const params::Names names(model);
    const auto ids = [](const std::vector<std::string> &texts) {
        json::Array list;
        for (const auto &one : texts)
            list.push_back({one});
        return json::Value{std::move(list)};
    };
    for (const auto &pattern : sketch.patterns) {
        json::Object fields;
        for (const auto &[name, field, said] : FIELDS) {
            const auto key = sketch::key_of(pattern.id, field);
            const params::Quantity now{kinds.of(key), sketch::value_of(pattern, field)};
            json::Object one{{"value", {now.value}}};
            const auto formula = feature.formulas.find(key);
            one.emplace("written", formula == feature.formulas.end() ? params::written_size(model, now) + (now.kind == params::Kind::angle ? "\xC2\xB0" : "")
                                                                     : params::shown_formula(model, formula->second, part, now));
            if (formula != feature.formulas.end()) { // a parameter may have a value that the field cannot have
                const auto result = params::field_value(names, part, formula->second, now.kind);
                const auto *quantity = std::get_if<params::Quantity>(&result);
                auto tried = pattern;
                if (quantity) {
                    if (const auto why = sketch::put(tried, field, quantity->value))
                        one.emplace("problem", said + *why);
                    else if (const auto together = sketch::problem(sketch, tried))
                        one.emplace("problem", *together);
                }
            }
            fields.emplace(name, json::Value{std::move(one)});
        }
        std::vector<std::string> copies, last;
        std::array<int, 2> furthest{-1, -1};
        std::size_t places = 1;
        for (const auto &place : sketch::places_of(pattern))
            places += std::find(pattern.out.begin(), pattern.out.end(), place) == pattern.out.end();
        for (const auto &entity : sketch.entities) {
            if (!entity.copied || entity.copied->pattern != pattern.id)
                continue;
            copies.push_back(entity.id);
            if (entity.copied->place > furthest) {
                furthest = entity.copied->place;
                last.clear();
            }
            if (entity.copied->place == furthest)
                last.push_back(entity.id);
        }
        const auto box = extent_of(sketch, last.empty() ? pattern.originals : last);
        json::Object one{{"id", {pattern.id}},
                         {"name", {sketch::name_of(pattern)}},
                         {"circular", {pattern.circular}},
                         {"originals", ids(pattern.originals)},
                         {"copies", ids(copies)},
                         {"label", {"\xC3\x97 " + std::to_string(places)}},
                         {"at", sketch_args::pair(box.low.x <= box.high.x ? box.high : sketch::Vec{pattern.about[0], pattern.about[1]})},
                         {"about", sketch_args::pair({pattern.about[0], pattern.about[1]})},
                         {"angle", {pattern.first.angle}},
                         {"angle2", {pattern.second.angle}},
                         {"fields", {std::move(fields)}}};
        if (!pattern.first.line.empty())
            one.emplace("line", pattern.first.line);
        if (!pattern.second.line.empty())
            one.emplace("line2", pattern.second.line);
        if (!pattern.centre.entity.empty()) {
            json::Object centre{{"entity", {pattern.centre.entity}}};
            if (pattern.centre.spot != sketch::Spot::whole)
                centre.emplace("at", std::string(sketch::name_of(pattern.centre.spot)));
            one.emplace("centre", std::move(centre));
        }
        all.push_back({std::move(one)});
    }
    return all;
}

} // namespace sketch_views
} // namespace core
