#include "core/exchange/views.h"

#include "core/bodies.h"
#include "core/eval/plan.h"
#include "core/exchange/shapes.h"

#include <string>
#include <utility>
#include <vector>

namespace core::exchange {
namespace {

json::Value read_export(const Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    json::Array bodies, exact;
    for (const auto &body : eval::plan_of(*model).bodies)
        if (body.merged_into.empty())
            bodies.push_back({json::Object{{"id", {body.id}}, {"name", {body_name(*model, body.id, body.name, body.part)}}}});
    for (const auto &one : qualities())
        exact.push_back({json::Object{{"id", {std::string(one.id)}}, {"distance", {one.distance}}, {"angle", {one.angle}}}});
    return {json::Object{{"bodies", {std::move(bodies)}}, {"qualities", {std::move(exact)}}}};
}

} // namespace

std::vector<NamedView> views() { return {{"export", &read_export}}; }

} // namespace core::exchange
