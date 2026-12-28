#include "core/sketch/dimension_commands.h"

#include "core/attach/attachment.h"
#include "core/params/parameters.h"
#include "core/sketch/args.h"
#include "core/sketch/commands.h"
#include "core/sketch/dimensions.h"
#include "core/sketch/fits.h"
#include "core/sketch/words.h"
#include "core/tolerance/tolerance.h"
#include "core/turning/profile.h"
#include "core/units.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core {
namespace {

using sketch_args::Changed;
using sketch_args::Outcome;
using sketch_args::pair;
using sketch_args::point_of;
using sketch_args::text;

constexpr double HALF = std::numbers::pi;

/** The dimension with an ID. */
std::vector<sketch::Constraint>::iterator dimension(sketch::Sketch &sketch, const std::string &id) {
    return std::find_if(sketch.constraints.begin(), sketch.constraints.end(), [&](const auto &one) { return one.id == id && one.value; });
}

Refusal unknown(const std::string &id) { return {"`args.rule` names no dimension of this sketch: " + id}; }

/** A way to make one formula of another, and the one that takes it back. */
struct Wrap {
    std::string_view before, after;

    std::string around(const std::string &formula) const { return std::string(before) + formula + std::string(after); }
    /** What is inside; nothing when the formula was not made so. */
    std::optional<std::string> inside(const std::string &formula) const {
        if (formula.size() <= before.size() + after.size() || !formula.starts_with(before) || !formula.ends_with(after))
            return {};
        const auto within = formula.substr(before.size(), formula.size() - before.size() - after.size());
        int depth = 0;
        for (const char one : within) {
            depth += one == '(' ? 1 : one == ')' ? -1 : 0;
            if (depth < 0)
                return {};
        }
        return depth == 0 ? std::optional(within) : std::nullopt;
    }
};

constexpr Wrap FROM_WHOLE{"360\xC2\xB0 - (", ")"}, FROM_HALF{"180\xC2\xB0 - (", ")"}, LESS{"(", ") - 180\xC2\xB0"}, MORE{"(", ") + 180\xC2\xB0"}, TWICE{"2 * (", ")"}, HALVED{"(", ") / 2"},
    NEGATED{"-(", ")"};

/** Another angle for the value of one: how the formula changes with it. */
std::pair<Wrap, Wrap> between(double was, double is) {
    const auto nearby = [](double a, double b) { return std::abs(a - b) < 1e-6; };
    if (nearby(was + is, 2 * HALF))
        return {FROM_WHOLE, FROM_WHOLE};
    if (nearby(was + is, HALF))
        return {FROM_HALF, FROM_HALF};
    return is < was ? std::pair{LESS, MORE} : std::pair{MORE, LESS};
}

/** What a formula becomes: the one that it was made of, when this takes the last change back. */
json::Value changed_formula(const json::Value &formula, const std::pair<Wrap, Wrap> &how) {
    auto out = *formula.as<json::Object>();
    const auto &was = *out.at("formula").as<std::string>();
    out["formula"] = json::Value{how.second.inside(was).value_or(how.first.around(was))};
    return {std::move(out)};
}

/**
 * A tolerance for its size written another way: twice or half as much for the other of radius and diameter, turned round for an
 * angle that is what another leaves of a turn. Nothing for a fit, which only a diameter has.
 */
std::optional<json::Value> restated(const json::Value &tolerance, const std::pair<Wrap, Wrap> &how) {
    const bool twice = how.first.before == TWICE.before, half = how.first.after == HALVED.after;
    const bool round = how.first.before == FROM_WHOLE.before || how.first.before == FROM_HALF.before;
    auto kept = *tolerance.as<json::Object>();
    const auto type = tolerance::type_named(text(tolerance, "type"));
    if (type == tolerance::Type::fit && (twice || half))
        return std::nullopt;
    if ((!twice && !half && !round) || (round && type == tolerance::Type::plus_minus))
        return tolerance;
    if (half)
        kept.erase("code");
    for (const char *end : {"upper", "lower"}) {
        const auto found = kept.find(end);
        if (found == kept.end())
            continue;
        auto amount = found->second.member("formula") ? changed_formula(found->second, round ? std::pair{NEGATED, NEGATED} : how) : found->second;
        auto written = *amount.as<json::Object>();
        written["value"] = json::Value{*found->second.member("value")->as<double>() * (twice ? 2 : half ? 0.5 : -1)};
        found->second = json::Value{std::move(written)};
    }
    if (round && kept.contains("upper") && kept.contains("lower"))
        std::swap(kept.at("upper"), kept.at("lower"));
    return json::Value{std::move(kept)};
}

/** Where a label of one angle goes for another: as far out, in the middle of that. */
std::optional<std::array<double, 2>> carried(const sketch::Sketch &sketch, const sketch::Constraint &was, const sketch::Constraint &is) {
    if (!was.label)
        return {};
    const auto measure = sketch::measure_of(sketch, is);
    if (!measure)
        return was.label;
    const double away = std::hypot((*was.label)[0], (*was.label)[1]), middle = measure->start + measure->sweep / 2;
    return std::array{away * std::cos(middle), away * std::sin(middle)};
}

/** Where a dimension measures. */
json::Object written(const sketch::Measure &measure) {
    using Form = sketch::Measure::Form;
    static constexpr const char *NAMES[] = {"straight", "radius", "diameter", "angle", "arc"};
    json::Object out{{"form", {std::string(NAMES[static_cast<int>(measure.form)])}}};
    if (measure.form == Form::straight) {
        out.emplace("from", pair(measure.from));
        out.emplace("to", pair(measure.to));
        out.emplace("way", pair(measure.way));
        return out;
    }
    out.emplace("middle", pair(measure.middle));
    if (measure.form != Form::angle)
        out.emplace("radius", measure.radius);
    out.emplace("start", measure.start);
    out.emplace("sweep", measure.sweep);
    json::Array sides;
    for (const auto &[from, to] : measure.sides)
        sides.push_back(pair({from, to}));
    if (!sides.empty())
        out.emplace("sides", std::move(sides));
    return out;
}

/** The label of a dimension, without the unit: `Ø22`, `105°`, `Ø22 H7` with its tolerance, or `(60)` when it only measures. */
std::string label_of(const sketch::Constraint &rule, const Display &display, const Feature *feature = nullptr) {
    const double size = std::abs(*rule.value);
    const bool angle = rule.type == "angle";
    auto text = angle ? sketch::degrees(size) : show_length(size, display).text;
    if (feature && rule.driving) { // trace: R-MACH-003.C8
        const double shown = angle ? size * 180 / HALF : size;
        text = tolerance::on_one_line(tolerance::with_tolerance(text, tolerance::of(*feature, rule.id, shown), shown, display, angle));
    }
    text = (rule.type == "diameter" || rule.type == "turning_diameter" ? "\xC3\x98" : rule.type == "radius" ? "R" : "") + text;
    return rule.driving ? text : sketch::fill(sketch::english(), "reference", {{"size", text}});
}

/** A dimension with what is needed to draw it. */
std::optional<json::Object> drawn(const sketch::Sketch &sketch, const sketch::Constraint &rule, const Display &display,
                                  const Feature *feature = nullptr) {
    const auto measure = sketch::measure_of(sketch, rule);
    if (!measure)
        return {};
    auto out = written(*measure);
    out.emplace("text", label_of(rule, display, feature));
    if (rule.label)
        out.emplace("at", pair(measure->place(*rule.label)));
    return out;
}

json::Value items(const std::vector<sketch::Item> &all) {
    json::Array out;
    for (const auto &item : all) {
        json::Object one{{"entity", {item.ref.entity}}};
        if (item.ref.spot != sketch::Spot::whole)
            one.emplace("at", std::string(sketch::name_of(item.ref.spot)));
        if (item.centre)
            one.emplace("centre", true);
        out.push_back({std::move(one)});
    }
    return {std::move(out)};
}

json::Value label(const sketch::Constraint &rule) { return pair(sketch::vec(*rule.label)); }

} // namespace

namespace sketch_commands {

Outcome place_label(const Model &before, const json::Value &args) {
    return with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        auto changed = was;
        const auto rule = dimension(changed, text(args, "rule"));
        if (rule == changed.constraints.end())
            return unknown(text(args, "rule"));
        const auto *given = args.member("at");
        if (!given) {
            rule->label.reset();
            return changed;
        }
        const auto at = point_of(*given);
        if (!at)
            return Refusal{"`args.at` must be two numbers, x and y"};
        const auto measure = sketch::measure_of(was, *rule);
        if (!measure)
            return Refusal{"This dimension cannot be drawn: " + rule->id};
        rule->label = measure->label(*at);
        return changed;
    });
}

Outcome restate_rule(const Model &before, const json::Value &args) {
    Kept kept;
    std::optional<json::Value> tolerance;
    const auto feature = attach::feature_of(before, text(args, "feature"));
    auto outcome = with_sketch(before, args, [&](const sketch::Sketch &was) -> Changed {
        auto changed = was;
        const auto rule = dimension(changed, text(args, "rule"));
        if (rule == changed.constraints.end())
            return unknown(text(args, "rule"));
        std::pair<Wrap, Wrap> how;
        if (const auto *type = args.member("type")) {
            const auto &to = *type->as<std::string>();
            if ((rule->type != "radius" && rule->type != "diameter") || rule->type == to)
                return Refusal{"This size cannot be shown as a " + to + "."};
            const bool twice = to == "diameter";
            rule->type = to;
            rule->value = *rule->value * (twice ? 2 : 0.5);
            how = twice ? std::pair{TWICE, HALVED} : std::pair{HALVED, TWICE};
        } else {
            const auto others = sketch::other_angles(was, *rule);
            const double number = *args.member("flip")->as<double>();
            if (number != std::floor(number) || number < 0 || number >= static_cast<double>(others.size()))
                return Refusal{"This angle has no such other value."};
            auto other = others[static_cast<std::size_t>(number)];
            how = between(*rule->value, *other.value);
            other.label = carried(was, *rule, other);
            rule->refs = std::move(other.refs);
            rule->turned = other.turned;
            rule->value = other.value;
            rule->label = other.label;
        }
        if (const auto formula = feature->formulas.find(rule->id); formula != feature->formulas.end())
            kept.emplace(rule->id, changed_formula(formula->second, how));
        if (const auto found = feature->tolerances.find(rule->id); found != feature->tolerances.end()) {
            tolerance = restated(found->second, how);
            if (!tolerance)
                return Refusal{"A fit belongs to a diameter. Take the fit away first."};
        }
        return changed;
    }, &kept);
    if (auto *applied = std::get_if<Applied>(&outcome); applied && tolerance)
        params::change_features(applied->model, [&](const Part &, const Feature &one) -> std::optional<Feature> {
            if (one.id != feature->id)
                return std::nullopt;
            Feature copy = one;
            copy.tolerances[text(args, "rule")] = *tolerance;
            return copy;
        });
    return outcome;
}

} // namespace sketch_commands

namespace sketch_views {

json::Value read_dimension(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    const auto read = sketch_commands::read(*model, text(args, "feature"));
    if (const auto *refused = std::get_if<Refusal>(&read))
        return {json::Object{{"problem", {refused->reason}}}};
    const auto &sketch = std::get<sketch::Sketch>(read);
    sketch::Pointing pointing;
    const auto &picks = *args.member("items")->as<json::Array>();
    const auto refs = sketch_commands::items_of(args);
    for (std::size_t i = 0; i < picks.size(); ++i) {
        const auto *edge = picks[i].member("edge");
        pointing.picks.push_back({refs[i], edge && *edge->as<bool>()});
    }
    if (const auto at = point_of(*args.member("at")))
        pointing.at = *at;
    if (const auto *other = args.member("other"))
        pointing.other = *other->as<bool>();
    if (const auto *origin = args.member("origin"))
        pointing.origin = *origin->as<bool>();
    if (const auto *want = args.member("want"))
        pointing.want = *want->as<std::string>();
    const auto feature = attach::feature_of(*model, text(args, "feature"));
    if (attach::is_turning(*feature) && turning::has_centre_line(sketch))
        pointing.turning = turning::CENTRE_LINE;
    const auto face = attach::place_of(*model, *feature).face;
    pointing.face = {face.width, face.height};

    auto found = sketch::offered(sketch, pointing);
    if (const auto *hint = std::get_if<std::string>(&found))
        return {json::Object{{"hint", {sketch::fill(sketch::english(), *hint, {})}}}};
    auto &offer = std::get<sketch::Offer>(found);
    const auto display = display_of(*model);
    json::Object out{{"type", {offer.rule.type}}};
    // A size that is there is changed instead, and one that the others decide only measures (R-SKT-049).
    if (const auto *there = sketch::sized_already(offer.sketch, offer.rule)) {
        const sketch::Names names(offer.sketch);
        std::vector<std::string> named;
        for (const auto &ref : there->refs)
            if (std::find(named.begin(), named.end(), names.of(ref)) == named.end())
                named.push_back(names.of(ref));
        const auto key = there->type == "angle" || named.size() < 2 ? "dimension.there" : "dimension.there.two";
        std::map<std::string, std::string, std::less<>> values{{"a", named.front()}, {"size", label_of(*there, display)}};
        if (named.size() > 1)
            values.emplace("b", named[1]);
        out.emplace("there", there->id);
        out.emplace("says", sketch::fill(sketch::english(), key, values));
    } else if (sketch::in_force(offer.sketch, offer.rule)) {
        out.emplace("measure", true);
        out.emplace("says", sketch::fill(sketch::english(), "dimension.given", {{"size", label_of(offer.rule, display)}}));
        offer.rule.driving = false;
    }
    if (auto one = drawn(offer.sketch, offer.rule, display))
        out.emplace("drawn", std::move(*one));
    out.emplace("said", offer.rule.type == "angle" ? sketch::degrees(std::abs(*offer.rule.value)) : sketch_commands::length_of(*model)(std::abs(*offer.rule.value)));
    out.emplace("items", items(offer.items));
    out.emplace("label", label(offer.rule));
    if (offer.rule.turned)
        out.emplace("turned", double(offer.rule.turned));
    json::Array turns, middles;
    for (const auto &turn : offer.turns)
        if (auto one = drawn(offer.sketch, turn, display))
            turns.push_back({std::move(*one)});
    for (const auto &id : offer.middles) {
        const auto &line = offer.sketch.find(id)->numbers;
        middles.push_back({json::Array{{line[0]}, {line[1]}, {line[2]}, {line[3]}}});
    }
    if (!turns.empty())
        out.emplace("turns", std::move(turns));
    if (!middles.empty())
        out.emplace("middles", std::move(middles));
    return {std::move(out)};
}

json::Value dimensions_of(const Model &model, const Feature &feature, const sketch::Sketch &sketch) {
    const auto display = display_of(model);
    json::Array out;
    for (const auto &rule : sketch.constraints) {
        if (!rule.value)
            continue;
        auto one = drawn(sketch, rule, display, &feature);
        if (!one)
            continue;
        one->emplace("rule", rule.id);
        if (!rule.driving)
            one->emplace("driving", false);
        out.push_back({std::move(*one)});
    }
    return {std::move(out)};
}

json::Value flips_of(const sketch::Sketch &sketch, const sketch::Constraint &rule) {
    json::Array out;
    for (const auto &other : sketch::other_angles(sketch, rule))
        out.push_back({sketch::degrees(*other.value)});
    return {std::move(out)};
}

} // namespace sketch_views
} // namespace core
