#include "core/exchange/step_export.h"

#include <algorithm>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

namespace core::exchange {

kernel::StepForm step_form(const std::string &id) { return id == "ap214" ? kernel::StepForm::ap214 : kernel::StepForm::ap242; }

std::vector<kernel::StepOut> step_bodies(const std::vector<const Source *> &bodies) {
    std::vector<kernel::StepOut> result;
    for (const auto *body : bodies) {
        const bool is_the_part = std::all_of(bodies.begin(), bodies.end(), [&](const Source *other) {
            return other == body || other->part != body->part || (!body->data.empty() && other->data == body->data);
        });
        result.push_back({.part = is_the_part ? body->part : body->name,
                          .name = body->name,
                          .colour = body->colour,
                          .shape = body->solid->shape,
                          .source = body->data,
                          .at = body->at});
    }
    return result;
}

std::size_t plain_threads(const std::vector<const Source *> &bodies) {
    std::set<std::string> walls;
    for (const auto *body : bodies)
        walls.insert(body->threads.begin(), body->threads.end());
    return walls.size();
}

} // namespace core::exchange
