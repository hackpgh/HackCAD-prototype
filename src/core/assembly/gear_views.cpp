#include "core/assembly/gear_views.h"

#include "core/assembly/gear_commands.h"
#include "core/assembly/gear_motors.h"
#include "core/assembly/gear_pairs.h"
#include "core/assembly/instances.h"
#include "core/assembly/lists.h"
#include "core/assembly/mates.h"
#include "core/assembly/motion_links.h"
#include "core/eval/key.h"
#include "core/eval/model_gears.h"
#include "core/features/gear_mesh.h"
#include "core/features/gear_teeth.h"
#include "core/kernel/motion.h"
#include "core/session.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using core::Model;
using features::gear::Pair;
using features::gear::Teeth;

/** Axes that lean more, in degrees, are not parallel: over 8 mm of width that is 0.007 mm. */
constexpr double LEAN = 0.05;
/** The outline of a gear that is only looked at may be this far from the true one, in mm. */
constexpr double DRAWN = 0.02;

/** A length with two decimals, as a printed gear is measured. */
std::string shown(const Model &model, double length) { return stock::length_text(std::round(length * 100) / 100, model.units); }

json::Object pair_json(const Model &model, const Pair &pair) {
    const auto *preset = features::gear::preset_of(pair.module);
    json::Object its{{"teeth", {json::Array{{static_cast<double>(pair.pinion)}, {static_cast<double>(pair.gear)}}}},
                     {"module", {pair.module}},
                     {"ratio", {pair.ratio()}},
                     {"ratioText", {features::gear::ratio_text(pair.ratio())}},
                     {"distance", {pair.distance()}},
                     {"distanceText", {shown(model, pair.distance())}}};
    if (preset)
        its.emplace("size", json::Value{std::string(preset->name)});
    return its;
}

/** The outline of a gear as x, y, x, y …, turned by an angle in degrees and moved. */
json::Value outline(const Teeth &teeth, double turn, const kernel::Vec3 &to) {
    json::Array all;
    const auto one = features::gear::tooth_points(teeth, DRAWN);
    for (int i = 0; i < teeth.count; ++i) {
        const double angle = (turn + 360.0 * i / teeth.count) * std::numbers::pi / 180, c = std::cos(angle), s = std::sin(angle);
        for (std::size_t k = 0; k + 1 < one.size(); ++k) // the last point is the first of the next tooth
            for (const double number : {to.x + c * one[k].x - s * one[k].y, to.y + s * one[k].x + c * one[k].y})
                all.push_back({std::round(number * 1e4) / 1e4});
    }
    return {std::move(all)};
}

/** Where both gears would stand, and their outlines in the axes of the large one. */
void draw(json::Object &its, const Model &model, const GearPair &pair) {
    const auto stand = stands(model, pair);
    const double way = stand.direction * std::numbers::pi / 180;
    its.emplace("at", numbers(at_of(gear_at(model, pair.gear))));
    its.emplace("height", json::Value{stand.height});
    its.emplace("width", json::Value{number_in(*pair.gear.gear, "width")});
    its.emplace("direction", json::Value{placed(model, pair).direction});
    its.emplace("outlines", json::Value{json::Array{
                                outline(eval::model_gears::teeth_of(model, *pair.pinion.gear), stand.turn,
                                        {stand.distance * std::cos(way), stand.distance * std::sin(way), 0}),
                                outline(eval::model_gears::teeth_of(model, *pair.gear.gear), 0, {0, 0, 0})}});
}

/** Two gears that stand nowhere yet, side by side with their teeth in each other. */
void draw_apart(json::Object &its, const Pair &pair) {
    its.emplace("outlines", json::Value{json::Array{outline(pair.small_one(), 180 + 180.0 / pair.pinion, {pair.distance(), 0, 0}),
                                                    outline(pair.large_one(), 0, {0, 0, 0})}});
}

json::Value gear_plan(const Model &model, const json::Value &args, const std::function<bool()> & /*stop*/) {
    const auto &type = *args.member("type")->as<std::string>();
    const auto &wanted = *args.member("args");
    const bool nowhere = type == "add_gear_pair" && !wanted.member("host") && !wanted.member("shafts");
    const auto tried = nowhere ? plan_teeth(model, wanted) : plan_gears(model, type, wanted);
    if (const auto *clash = std::get_if<Clash>(&tried))
        return {json::Object{{"fits", {false}}, {"reason", {clash->reason}}, {"offers", {json::Array{}}}, {"remarks", {json::Array{}}}}};
    const auto &plan = std::get<GearPlan>(tried);
    json::Array offers;
    for (const auto &one : plan.choice.offers)
        offers.push_back({pair_json(model, one)});
    const double nozzle = nozzle_of(model);
    json::Object all{{"fits", {plan.choice.pair.has_value()}},
                     {"offers", {std::move(offers)}},
                     {"asked", {plan.choice.asked}},
                     {"askedText", {features::gear::ratio_text(plan.choice.asked)}},
                     {"backlash", {plan.backlash}},
                     {"printed", {plan.printed}},
                     {"remarks", {json::Array{}}}};
    if (plan.distance) {
        all.emplace("fixed", json::Value{*plan.distance});
        all.emplace("fixedText", json::Value{shown(model, *plan.distance)});
    }
    if (!plan.choice.pair) {
        all.emplace("reason", json::Value{plan.choice.problem});
        return {std::move(all)};
    }
    const auto &pair = *plan.choice.pair;
    all.insert_or_assign("remarks", texts(features::gear::remarks(pair, nozzle)));
    all.emplace("least", json::Value{static_cast<double>(features::gear::least_teeth(pair.module, pair.angle, pair.backlash, nozzle))});
    all.emplace("angle", json::Value{pair.angle});
    all.emplace("pair", json::Value{pair_json(model, pair)});
    const bool exact = std::abs(pair.ratio() - plan.choice.asked) < 1e-9;
    all.emplace("exact", json::Value{exact});
    // Two digits read the same for 2.33 and 7 : 3, so what differs gets as many digits as it takes to see it.
    for (int digits = 2; !exact && digits <= 6; ++digits) {
        auto asked = features::gear::ratio_text(plan.choice.asked, digits), real = features::gear::ratio_text(pair.ratio(), digits);
        if (asked == real)
            continue;
        all.insert_or_assign("askedText", json::Value{std::move(asked)});
        all.insert_or_assign("realText", json::Value{std::move(real)});
        break;
    }
    if (const auto link = find_link(plan.made.model, plan.link))
        if (const auto made = pair_of(plan.made.model, *link))
            draw(all, plan.made.model, *made);
    if (nowhere)
        draw_apart(all, pair);
    return {std::move(all)};
}

// --------------------------------------------------------------------------------------------------------- the full turn

/** Differs when a gear, its bore, or how the two stand to each other is another one (R-MOT-004 C6); running them changes nothing. */
std::string mesh_key(const Model &model, const GearPair &pair) {
    eval::Hasher all;
    const auto where = placed(model, pair);
    for (const double number : {where.distance, where.direction, where.height, where.way, where.lean})
        all.add(std::round(number * 1e6) / 1e6 + 0.0); // + 0.0: no -0
    for (const auto *gear : {&pair.pinion, &pair.gear}) {
        const auto teeth = eval::model_gears::teeth_of(model, *gear->gear);
        for (const double number : {static_cast<double>(teeth.count), teeth.module, teeth.angle, teeth.backlash, number_in(*gear->gear, "width"),
                                    number_in(*gear->gear, "bore"), number_in(*gear->gear, "flat")})
            all.add(number);
    }
    all.add(per_degree(*pair.link, true, 0));
    return eval::text_of(all.key());
}

json::Value mesh_check(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto link = find_link(model, *args.member("link")->as<std::string>());
    const auto pair = link ? pair_of(model, *link) : std::nullopt;
    if (!pair)
        return {json::Object{{"state", {std::string("none")}}, {"said", {std::string("This link is no pair of gears that HackCAD made.")}}, {"key", {std::string()}}}};
    const auto its = [&](const char *state, std::string said) {
        return json::Object{{"state", {std::string(state)}}, {"said", {std::move(said)}}, {"key", {mesh_key(model, *pair)}}};
    };
    const auto where = stands(model, *pair);
    if (where.lean > LEAN)
        return {its("lean", "The two shafts are not parallel, so the teeth do not run in each other.")};
    // The widths of both along the axis of the large gear.
    const double wide = number_in(*pair->pinion.gear, "width");
    const double low = std::max(0.0, where.way > 0 ? where.height : where.height - wide);
    const double high = std::min(number_in(*pair->gear.gear, "width"), where.way > 0 ? where.height + wide : where.height);
    if (high - low < features::gear::OVERLAP)
        return {its("beside", "The two gears are not at the same height, so their teeth pass beside each other.")};
    const auto mesh = features::gear::check(standing(model, *pair), stop);
    if (!mesh)
        return {};
    const auto with = [&](const char *state, const features::gear::Place &place, const std::string &before, const std::string &after) {
        const auto angle = stock::decimals(std::round(place.angle * 10) / 10);
        auto all = its(state, before + shown(model, place.size) + after + angle + "° of the large gear.");
        all.emplace("angle", json::Value{place.angle});
        all.emplace("size", json::Value{place.size});
        return all;
    };
    auto all = mesh->overlap ? with("overlap", *mesh->overlap, "The teeth run ", " into each other, first at ")
               : mesh->apart ? with("apart", *mesh->apart, "The teeth are ", " apart and lose contact, first at ")
                             : its("free", "No tooth collisions in a full turn.");
    all.emplace("looked", json::Value{static_cast<double>(mesh->looked)});
    return {std::move(all)};
}

template <json::Value (*VIEW)(const Model &, const json::Value &, const std::function<bool()> &)>
json::Value at_once(const core::Session &session, const json::Value &args) {
    return VIEW(*session.document().snapshot(), args, [] { return false; });
}

} // namespace

std::optional<json::Value> gears_shown(const Model &model, const MotionLink &link) {
    const auto pair = pair_of(model, link);
    if (!pair)
        return std::nullopt;
    const auto teeth = teeth_of(model, *pair);
    auto its = pair_json(model, teeth);
    const double distance = placed(model, *pair).distance;
    its.insert_or_assign("distance", json::Value{distance});
    its.insert_or_assign("distanceText", json::Value{shown(model, distance)});
    its.emplace("angle", json::Value{teeth.angle});
    its.emplace("backlash", json::Value{teeth.backlash});
    its.emplace("printed", json::Value{!pair->gear.gear->params.contains("backlash")});
    its.emplace("fixed", json::Value{pair->fixed()});
    its.emplace("direction", json::Value{placed(model, *pair).direction});
    its.emplace("steps", json::Value{json::Array{{pair->pinion.gear->id}, {pair->gear.gear->id}}});
    json::Array driven;
    for (const auto &motor : motors_of(model, *pair))
        driven.push_back({(motor.on_pinion ? pair->pinion : pair->gear).joint->id});
    its.emplace("motors", json::Value{std::move(driven)});
    its.emplace("meshKey", json::Value{mesh_key(model, *pair)});
    return json::Value{std::move(its)};
}

std::vector<core::NamedView> gear_views() {
    return {{"gear_plan", &at_once<&gear_plan>, true}, {"mesh_check", &at_once<&mesh_check>}};
}

std::vector<core::ApartView> gear_apart_views() { return {{"gear_plan", &gear_plan}, {"mesh_check", &mesh_check}}; }

} // namespace assembly
