#include "core/tolerance/commands.h"

#include "core/attach/attachment.h"
#include "core/drawing/dimensions.h"
#include "core/drawing/sizes.h"
#include "core/json_fields.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/bores.h"
#include "core/kernel/measure.h"
#include "core/sketch/words.h"
#include "core/tolerance/iso286.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::tolerance {
namespace {

using json_fields::text_of;
using kernel::Vec3;
using Stop = std::function<bool()>;

/** Points and radii that differ by less are the same, in mm; directions, as the part of a length across them. */
constexpr double SAME = 1e-4, STRAIGHT = 1e-6;

json::Value words(const std::string &text) { return {text}; }
json::Value message(const std::string &text) { return {json::Object{{"message", words(text)}}}; }

Vec3 plus(const Vec3 &a, const Vec3 &b, double times) { return {a.x + b.x * times, a.y + b.y * times, a.z + b.z * times}; }
double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
double length(const Vec3 &a) { return std::sqrt(dot(a, a)); }
json::Value triple(const Vec3 &a) { return {json::Array{{a.x}, {a.y}, {a.z}}}; }

/** What the panel shows of one size. */
struct Shown {
    Sized size;
    Display display;
    std::string prefix; ///< `Ø` or `R`.
    std::string side;   ///< `hole` or `shaft`, where that is known.
    std::optional<Tolerance> now;
    json::Value kept = {}; ///< The tolerance as it is kept, for its formulas.
};

std::string size_text(const Shown &shown) {
    return shown.size.angle ? sketch::degrees(shown.size.value * std::numbers::pi / 180) : show_length(shown.size.value, shown.display).text;
}

/** A value as someone types it: a `-` from the keyboard, no plus and no sign for degrees. */
std::string typed(std::string text) {
    const std::string minus = "\xE2\x88\x92", degrees = "\xC2\xB0";
    if (text.starts_with(minus))
        text.replace(0, minus.size(), "-");
    if (text.ends_with(degrees))
        text.resize(text.size() - degrees.size());
    return text.starts_with('+') ? text.substr(1) : text;
}

/** The values of a tolerance for the fields of a panel: the formula where there is one, else the number. */
json::Object fields_of(const Shown &shown, const Tolerance &tolerance, const json::Value &kept) {
    const auto texts = texts_of(tolerance, shown.size.value, shown.display, shown.size.angle);
    const bool limits = tolerance.type == Type::limits;
    json::Object result{{"type", words(std::string(name_of(tolerance.type)))},
                        {"code", words(tolerance.code)},
                        {"upper", words(typed(limits ? texts.largest : texts.upper))},
                        {"lower", words(typed(limits ? texts.smallest : texts.lower))}};
    for (const char *end : {"upper", "lower"})
        if (const auto *amount = kept.member(end))
            if (const auto formula = text_of(*amount, "formula"); !formula.empty())
                result[end] = words(formula);
    return result;
}

/** The two limits of a fit, such as `22.000` and `22.021`, and how far they are from the size. */
json::Object limits_of(const Shown &shown, const Tolerance &fit) {
    const auto texts = texts_of(fit, shown.size.value, shown.display, false);
    return {{"code", words(fit.code)},
            {"smallest", words(texts.smallest)},
            {"largest", words(texts.largest)},
            {"upper", words(texts.upper)},
            {"lower", words(texts.lower)},
            {"above", {fit.upper}},
            {"below", {fit.lower}}};
}

Tolerance fit_of(const std::string &code, double size) {
    return read({json::Object{{"type", words("fit")}, {"code", words(code)}}}, size);
}

/** The gap between a hole and a shaft: `gap`, `overlap`, or `either` when it depends on how the two turn out (R-MACH-003 C3). */
json::Value gap_json(const Shown &shown, const Tolerance &hole, const Tolerance &shaft) {
    const auto gap = gap_of({hole.upper, hole.lower}, {shaft.upper, shaft.lower});
    const auto one = [&](double value) { // written as a fit writes its limits
        return texts_of({.type = Type::fit, .upper = 0, .lower = 0, .code = {}, .known = true}, std::abs(value), shown.display, false).largest;
    };
    const bool overlap = gap.smallest < 0 && gap.largest <= 0; // then the deepest one is the largest
    return {json::Object{{"kind", words(gap.smallest >= 0 ? "gap" : overlap ? "overlap" : "either")},
                         {"smallest", words(one(overlap ? gap.largest : gap.smallest))},
                         {"largest", words(one(overlap ? gap.smallest : gap.largest))}}};
}

// trace: R-MACH-003.C3 R-MACH-003.C5
void add_fits(json::Object &reply, const Shown &shown) {
    const auto &table = fit_table();
    json::Array fits, holes, shafts;
    for (const auto &zone : table.zones)
        (zone.hole ? holes : shafts).push_back({limits_of(shown, fit_of(zone.code, shown.size.value))});
    for (const auto &pair : table.pairs) {
        const auto hole = fit_of(pair.hole, shown.size.value), shaft = fit_of(pair.shaft, shown.size.value);
        fits.push_back({json::Object{{"id", words(pair.id)},
                                     {"name", words(pair.name)},
                                     {"use", words(pair.use)},
                                     {"hole", words(pair.hole)},
                                     {"shaft", words(pair.shaft)},
                                     {"gap", gap_json(shown, hole, shaft)}}});
    }
    reply.emplace("fits", json::Value{std::move(fits)});
    reply.emplace("holes", json::Value{std::move(holes)});
    reply.emplace("shafts", json::Value{std::move(shafts)});
}

/** The fit whose code stands beside typed values, where the table has it. */
std::optional<Tolerance> standard_of(const Tolerance &tolerance, double size) {
    if (tolerance.type == Type::fit || tolerance.code.empty())
        return {};
    auto standard = fit_of(tolerance.code, size);
    return standard.known ? std::optional(std::move(standard)) : std::nullopt;
}

/** Whether typed values are still those of the fit. Inches show four places, so they come back half of the last one off. */
bool is_same(const Tolerance &one, const Tolerance &standard, const Display &display) {
    const double close = display.units == Units::mm ? 1e-7 : 0.5001e-4 * 25.4;
    return std::abs(standard.upper - one.upper) < close && std::abs(standard.lower - one.lower) < close;
}

/** What a tolerance says of a size: its label, the sizes it allows and, for typed values, the fit they stand in for. */
void add_tolerance(json::Object &reply, const Shown &shown, const std::optional<Tolerance> &tolerance) {
    const auto label = with_tolerance(size_text(shown), tolerance, shown.size.value, shown.display, shown.size.angle);
    reply.emplace("label", words(shown.prefix + on_one_line(label)));
    if (!tolerance)
        return;
    reply.emplace("problem", words(problem_of(*tolerance, shown.size.value).value_or(std::string())));
    if (tolerance->known) {
        const auto texts = texts_of(*tolerance, shown.size.value, shown.display, shown.size.angle);
        reply.emplace("allowed", json::Value{json::Object{{"smallest", words(texts.smallest)}, {"largest", words(texts.largest)}}});
    }
    if (const auto standard = standard_of(*tolerance, shown.size.value)) { // trace: UXR-MACH-001.C2
        auto one = limits_of(shown, *standard);
        one.emplace("same", json::Value{is_same(*tolerance, *standard, shown.display)});
        reply.emplace("standard", json::Value{std::move(one)});
    }
}

/** One size: `{feature, field}` of the model or `{measured}` of a sheet; `draft` is what is typed and not kept yet. */
json::Value read_tolerance(const Session &session, const json::Value &args) {
    const auto model = session.document().snapshot();
    Shown shown{.size = {}, .display = display_of(*model), .prefix = {}, .side = {}, .now = {}};
    if (const auto *measured = args.member("measured")) {
        const auto last = drawing::measured_of(*measured);
        shown.size = sized(last);
        shown.now = last.tolerance;
        shown.prefix = last.form == drawing::Measured::Form::radius ? "R" : shown.size.across ? "\xC3\x98" : "";
    } else {
        const auto id = text_of(args, "feature"), field = text_of(args, "field");
        const auto size = sized(*model, id, field);
        if (const auto *refused = std::get_if<Refusal>(&size))
            return message(refused->reason);
        shown.size = std::get<Sized>(size);
        shown.now = of(*attach::feature_of(*model, id), field, shown.size.value);
        const auto &tolerances = attach::feature_of(*model, id)->tolerances;
        if (const auto found = tolerances.find(field); found != tolerances.end())
            shown.kept = found->second;
        shown.prefix = shown.size.across ? "\xC3\x98" : "";
        shown.side = shown.size.across && is_hole(*model, id) ? "hole" : "";
    }
    json::Object reply{{"size", words(shown.prefix + size_text(shown))},
                       {"value", {shown.size.value}},
                       {"angle", {shown.size.angle}},
                       {"across", {shown.size.across}},
                       {"side", words(shown.side)},
                       {"covered", {shown.size.across && covered(shown.size.value)}},
                       {"coverage", words(coverage())}};
    const auto &table = fit_table();
    reply.emplace("source", json::Value{json::Object{{"standard", words(table.standard)},
                                                     {"edition", words(table.edition)},
                                                     {"link", words(table.link)},
                                                     {"checked", words(table.checked)}}});
    if (shown.now)
        reply.emplace("now", json::Value{fields_of(shown, *shown.now, shown.kept)});
    auto tolerance = shown.now;
    if (const auto *draft = args.member("draft")) {
        const auto wanted = asked(*model, shown.size, *draft);
        if (const auto *refused = std::get_if<Refusal>(&wanted)) {
            reply.emplace("refused", words(refused->reason));
            tolerance.reset();
        } else {
            const auto &answer = std::get<Asked>(wanted);
            tolerance = text_of(*draft, "type") == "none" ? std::nullopt : std::optional(answer.tolerance);
        }
    }
    // The same values under each type, so that changing the type keeps them.
    if (tolerance && tolerance->known) {
        const auto standard = standard_of(*tolerance, shown.size.value);
        const bool from_fit = standard && is_same(*tolerance, *standard, shown.display); // its own values, not the rounded ones again
        json::Array as;
        for (const auto type : {Type::plus_minus, Type::deviations, Type::limits}) {
            auto other = from_fit ? *standard : *tolerance;
            other.type = type;
            if (type == Type::plus_minus)
                other.upper = std::max(std::abs(other.upper), std::abs(other.lower));
            as.push_back({fields_of(shown, other, {})});
        }
        reply.emplace("as", json::Value{std::move(as)});
    }
    add_tolerance(reply, shown, tolerance);
    if (shown.size.across && covered(shown.size.value)) {
        add_fits(reply, shown);
        const auto hole = text_of(args, "hole"), shaft = text_of(args, "shaft");
        const auto *a = zone_of(hole), *b = zone_of(shaft);
        if (a && b && a->hole && !b->hole)
            reply.emplace("gap", gap_json(shown, fit_of(hole, shown.size.value), fit_of(shaft, shown.size.value)));
    }
    return {std::move(reply)};
}

/** Where a size is measured, for finding the round faces that have it. */
struct Round {
    std::string feature; ///< Of a hole: only its own faces.
    Vec3 centre, axis;
    double radius = 0;
    bool several = false; ///< It stands for equal ones, which are elsewhere.
};

/** A round face of the part. */
struct Wall {
    std::string body, path;
    std::uint32_t number = 0;
    Vec3 at, axis;
    double radius = 0;
    std::optional<Vec3> opening; ///< Of a wall around a hole: its end towards who looks from the front, the right and above.
};

/** Where a hole opens towards the isometric view, so that its label is not hidden in the part. */
std::optional<Vec3> opening_of(const std::vector<kernel::HollowWall> &walls, std::uint32_t face) {
    const auto wall = std::find_if(walls.begin(), walls.end(), [&](const auto &one) { return one.face == face; });
    if (wall == walls.end())
        return {};
    const bool to = dot(wall->axis, {1, -1, 1}) >= 0;
    return plus(wall->at, wall->axis, to ? wall->to : wall->from);
}

std::vector<Wall> walls_of(const drawing::Evaluated &evaluated, const std::string &part, const Stop &stop) {
    std::vector<Wall> walls;
    for (const auto &planned : evaluated.plan.bodies) {
        if (planned.part != part || !planned.merged_into.empty() || (stop && stop()))
            continue;
        const auto body = evaluated.bodies(planned.id);
        if (!body)
            continue;
        const auto anatomy = kernel::anatomy(body->shape());
        if (!anatomy)
            continue;
        std::vector<std::uint32_t> all;
        for (std::size_t i = 0; i < anatomy->faces.size(); ++i)
            all.push_back(static_cast<std::uint32_t>(i + 1));
        const auto looks = kernel::looks(body->shape(), kernel::Part::face, all);
        const auto hollow = kernel::hollow_walls(body->shape());
        for (std::size_t i = 0; looks && hollow && i < all.size(); ++i) {
            if ((*looks)[i].form != kernel::Form::cylinder || !(*looks)[i].direction)
                continue;
            const auto size = kernel::size_of(body->shape(), kernel::Part::face, all[i]);
            if (!size || !size->radius || !size->centre)
                continue;
            const auto name = body->name_of(kernel::Part::face, all[i], planned.id);
            walls.push_back({.body = planned.id,
                             .path = name ? name->path : std::string(),
                             .number = all[i],
                             .at = *size->centre,
                             .axis = *(*looks)[i].direction,
                             .radius = *size->radius,
                             .opening = opening_of(*hollow, all[i])});
        }
    }
    return walls;
}

bool has(const Round &round, const Wall &wall) {
    if (std::abs(round.radius - wall.radius) > SAME || (!round.feature.empty() && !drawing::tells_of(wall.path, round.feature)))
        return false;
    if (std::abs(dot(round.axis, wall.axis)) < 1 - STRAIGHT)
        return false;
    const auto apart = plus(wall.at, round.centre, -1);
    return round.several || length(plus(apart, round.axis, -dot(apart, round.axis))) < SAME;
}

/** A size of a part, as the list of the tool shows it. */
json::Value entry(const Model &model, const drawing::ModelSize &size, const std::string &field, const std::string &name, const Sized &sized,
                  const std::optional<Round> &round, const std::vector<Wall> &walls) {
    const auto feature = attach::feature_of(model, size.source.feature);
    const auto now = of(*feature, field, sized.value);
    const bool radius = size.plain.form == drawing::Measured::Form::radius;
    const auto display = display_of(model);
    const auto plain = sized.angle ? sketch::degrees(sized.value * std::numbers::pi / 180) : show_length(sized.value, display).text;
    json::Object one{{"feature", words(feature->id)},
                     {"field", words(field)},
                     {"name", words(name)},
                     {"across", {sized.across}},
                     {"toleranced", {now.has_value()}},
                     {"label", words((radius ? "R" : sized.across ? "\xC3\x98" : "") + on_one_line(with_tolerance(plain, now, sized.value, display, sized.angle)))}};
    json::Array faces;
    std::optional<Vec3> opening;
    for (const auto &wall : walls)
        if (round && has(*round, wall)) {
            if (!opening)
                opening = wall.opening;
            faces.push_back({json::Object{{"body", words(wall.body)}, {"face", {static_cast<double>(wall.number)}}}});
        }
    one.emplace("side", words(!sized.across ? "" : is_hole(model, feature->id) || opening ? "hole" : faces.empty() ? "" : "shaft"));
    one.emplace("faces", json::Value{std::move(faces)});
    if (size.shape) {
        const auto &shape = *size.shape;
        if (!shape.first.empty() && !shape.second.empty() && size.plain.form == drawing::Measured::Form::straight) {
            const auto &from = shape.first.front();
            const auto to = plus(from, shape.way, dot(plus(shape.second.front(), from, -1), shape.way));
            one.emplace("points", json::Value{json::Array{triple(from), triple(to)}});
            one.emplace("at", triple(plus(from, plus(to, from, -1), 0.5)));
        } else {
            one.emplace("at", triple(opening.value_or(shape.centre)));
        }
    }
    return {std::move(one)};
}

// trace: SCR-MACH-02.I1 R-MACH-002.C1
json::Value read_sizes(const Model &model, const json::Value &args, const Stop &stop) {
    const auto id = text_of(args, "part");
    const auto part = std::find_if(model.parts.begin(), model.parts.end(), [&](const auto &one) { return one->id == id; });
    if (part == model.parts.end())
        return message("There is no part " + id);
    const auto stopped = [] { return json::Value{json::Object{{"stopped", {true}}}}; };
    const auto evaluated = drawing::Evaluated::of(model, stop);
    if (!evaluated)
        return stopped();
    const auto walls = walls_of(*evaluated, id, stop);
    json::Array sizes;
    for (const auto &size : drawing::sizes_of(model, evaluated->plan, evaluated->bodies, **part, {}, drawing::Sketches::all)) {
        if (stop && stop())
            return stopped();
        const auto add = [&](const std::string &field, const std::string &name, bool round) {
            const auto found = sized(model, size.source.feature, field);
            const auto *one = std::get_if<Sized>(&found);
            if (!one)
                return;
            std::optional<Round> where;
            if (size.shape && round) {
                const auto &shape = *size.shape;
                const bool hole = size.source.size == "hole";
                where = Round{.feature = hole ? size.source.feature : std::string(),
                              .centre = shape.centre,
                              .axis = shape.normal,
                              .radius = size.plain.form == drawing::Measured::Form::radius ? one->value : one->value / 2,
                              .several = size.plain.count > 1};
                if (size.plain.round && !shape.first.empty() && !shape.second.empty()) { // across a turned part, square to its axis
                    const auto &n = shape.normal, &w = shape.way;
                    where->axis = {n.y * w.z - n.z * w.y, n.z * w.x - n.x * w.z, n.x * w.y - n.y * w.x};
                    where->centre = plus(shape.first.front(), plus(shape.second.front(), shape.first.front(), -1), 0.5);
                }
            }
            sizes.push_back(entry(model, size, field, name, *one, where, walls));
        };
        const auto form = size.plain.form;
        if (size.source.size != "hole") {
            add(size.source.size, size.name, form == drawing::Measured::Form::diameter || form == drawing::Measured::Form::radius || size.plain.round);
            continue;
        }
        add("diameter", size.name + " \xC2\xB7 diameter", true);
        const auto feature = attach::feature_of(model, size.source.feature);
        const json::Value params{feature->params};
        const auto kind = text_of(params, "kind");
        if (!json_fields::yes(params, "through", false))
            add("depth", size.name + " \xC2\xB7 depth", false);
        if (kind == "counterbore" || kind == "countersink")
            add("head", size.name + " \xC2\xB7 head", true);
        if (kind == "counterbore")
            add("headDepth", size.name + " \xC2\xB7 head depth", false);
        if (kind == "slot")
            add("length", size.name + " \xC2\xB7 length", false);
    }
    return {json::Object{{"sizes", {std::move(sizes)}}}};
}

json::Value read_sizes_now(const Session &session, const json::Value &args) { return read_sizes(*session.document().snapshot(), args, {}); }

} // namespace

std::vector<NamedView> views() { return {{"tolerance", &read_tolerance}, {"tolerance_sizes", &read_sizes_now, true}}; }

std::vector<ApartView> apart_views() { return {{"tolerance_sizes", &read_sizes}}; }

} // namespace core::tolerance
