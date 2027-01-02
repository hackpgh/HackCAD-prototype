/**
 * @file
 * The views `depths_of_model` (R-CAM-032), the depth picture of a body as it is now, which nothing made with it follows, and `depths_of_relief`,
 * the one that a relief keeps.
 */
#include "core/carving/carving.h"
#include "core/carving/depths.h"
#include "core/carving/from_model.h"
#include "core/eval/evaluator.h"
#include "core/eval/model_carving.h"
#include "core/eval/plan.h"
#include "core/history/stoppable.h"
#include "core/json.h"
#include "core/kernel/kernel.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::carving {
namespace {

/** Of the triangles of a smooth body: how far they may be from it at the least, and the largest angle between two. The distance alone
 * makes them good enough; with a small angle the kernel takes minutes for a relief (300 x 300 poles: 2 s with 20 degrees, 84 s with 5). */
constexpr double FINE_CHORD = 0.005, FINE_ANGLE = 20;

json::Value problem(std::string text) { return {json::Object{{"problem", {std::move(text)}}}}; }

/** How far triangles may be from the surface: finer than can be cut, but not so fine that a large body takes minutes. */
double chord_of(const kernel::Shape &shape) {
    const auto measured = kernel::measure(shape);
    if (!measured)
        return FINE_CHORD;
    const auto &[low, high] = std::pair{measured->low, measured->high};
    return std::max(FINE_CHORD, std::hypot(high.x - low.x, high.y - low.y, high.z - low.z) / 100'000);
}

json::Value read_depths_of_model(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto &id = *args.member("body")->as<std::string>();
    std::atomic<bool> halt{false};
    const auto how = history::stoppable_how(halt, stop, false);
    const auto results = eval::evaluate(eval::plan_of(model, id), how);
    const auto *body = results ? results->body(id) : nullptr;
    if (!body || !body->solid)
        return problem("The body cannot be computed as it is now.");
    auto mesh = body->solid->mesh;
    if (!mesh) {
        const auto made = eval::triangles_of(*body->solid, chord_of(body->solid->shape), FINE_ANGLE);
        if (!made)
            return problem("The body cannot be turned into triangles.");
        mesh = *made;
    }
    kernel::Vec3 toward{0, 0, 1};
    if (const auto *given = args.member("direction")) {
        const auto &numbers = *given->as<json::Array>();
        toward = {*numbers[0].as<double>(), *numbers[1].as<double>(), *numbers[2].as<double>()};
    }
    const auto *spacing = args.member("spacing");
    const double wanted = spacing ? *spacing->as<double>() : USUAL_SPACING;
    const auto seen = seen_from(*mesh, toward, wanted, stop);
    if (const auto *why = std::get_if<Refusal>(&seen))
        return problem(why->reason);
    const auto &found = std::get<Seen>(seen);
    return {json::Object{{"depths", {kept_text(found.depths)}},
                         {"width", {found.depths.across}},
                         {"height", {found.depths.down}},
                         {"range", {found.range}},
                         {"spacing", {found.spacing}},
                         {"coarser", {found.spacing > wanted * 1.001}},
                         {"hidden", {found.hidden}}}};
}

json::Value read_depths_of_model_now(const Session &session, const json::Value &args) {
    return read_depths_of_model(*session.document().snapshot(), args, {});
}

json::Value read_depths_of_relief(const Session &session, const json::Value &args) {
    const auto &id = *args.member("feature")->as<std::string>();
    const auto plan = eval::plan_of(*session.document().snapshot());
    for (const auto &body : plan.bodies)
        for (const auto &step : body.steps) {
            if (step.id != id || step.type != eval::model_carving::TYPE || !step.data)
                continue;
            const auto kept = depths_from(*step.data);
            return kept ? json::Value{json::Object{{"depths", {*step.data}}, {"report", report_json(*kept)}}} : problem("The depth picture of the relief is damaged.");
        }
    return problem(id + " is no relief.");
}

} // namespace

std::vector<NamedView> views() { return {{"depths_of_model", &read_depths_of_model_now}, {"depths_of_relief", &read_depths_of_relief}}; }

std::vector<ApartView> apart_views() { return {{"depths_of_model", &read_depths_of_model}}; }

} // namespace core::carving
