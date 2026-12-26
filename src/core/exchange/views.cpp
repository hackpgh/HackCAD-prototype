#include "core/exchange/views.h"

#include "core/bodies.h"
#include "core/eval/plan.h"
#include "core/exchange/import_commands.h"
#include "core/exchange/shapes.h"
#include "core/print/process.h"

#include <string>
#include <utility>
#include <vector>

namespace core::exchange {
namespace {

json::Value read_export(const Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    json::Array bodies, by_hand, exact;
    const auto plan = eval::plan_of(*model);
    for (const auto &body : plan.bodies)
        if (body.merged_into.empty())
            (print::counts(print::process_of(*model, plan, body), print::Output::files) ? bodies : by_hand)
                .push_back({json::Object{{"id", {body.id}}, {"name", {body_name(*model, body.id, body.name, body.part)}}}});
    for (const auto &one : qualities())
        exact.push_back({json::Object{{"id", {std::string(one.id)}}, {"distance", {one.distance}}, {"angle", {one.angle}}}});
    json::Object result{{"bodies", {std::move(bodies)}}, {"qualities", {std::move(exact)}}};
    if (!by_hand.empty())
        result.emplace("byHand", json::Value{std::move(by_hand)});
    return {std::move(result)};
}

} // namespace

std::vector<NamedView> views() { return {{"export", &read_export}, {"imports", &read_imports}}; }

} // namespace core::exchange
