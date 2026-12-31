#include "core/attach/outline.h"

#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/attach/projection.h"
#include "core/kernel/project.h"
#include "core/sketch/suggest.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace core::attach {

std::vector<sketch::Entity> outline_of(const Model &model, const std::string &id, const std::vector<sketch::Vec> &points, double reach) {
    const auto sketch = feature_of(model, id);
    const auto attachment = sketch ? sketch->params.find("attachment") : json::Object::const_iterator{};
    if (!sketch || attachment == sketch->params.end() || !attachment->second.member("face") || attachment->second.member("at"))
        return {};
    const auto cut = before_sketch(model, *sketch);
    const auto found = find_face(cut, attachment->second);
    if (!found.body || found.outcome.state != naming::Outcome::State::found)
        return {};
    const auto &faces = found.outcome.numbers;
    const auto is_ours = [&](std::uint32_t face) { return std::find(faces.begin(), faces.end(), face) != faces.end(); };
    const auto &index = found.body->index;
    const auto &all = index.anatomy().edges;
    std::vector<std::uint32_t> edges;
    for (std::uint32_t i = 1; i <= all.size(); ++i)
        if (!index.is_seam(i) && !all[i - 1].tip && (is_ours(all[i - 1].first) || is_ours(all[i - 1].second)))
            edges.push_back(i);
    const auto shadows = kernel::project(found.body->shape(), edges, place_of(model, *sketch).face.plane);
    if (!shadows)
        return {};
    const auto &feature = *attachment->second.member("face")->member("feature")->as<std::string>();
    std::vector<sketch::Entity> outline;
    for (std::size_t i = 0; i < edges.size(); ++i) {
        const auto kind = kind_of((*shadows)[i].form);
        if (kind == sketch::Kind::spline || kind == sketch::Kind::point)
            continue;
        sketch::Entity edge{"outline-" + std::to_string(i + 1), kind, (*shadows)[i].numbers, true, true};
        sketch::Sketch alone;
        alone.entities = {edge};
        if (std::none_of(points.begin(), points.end(), [&](const auto &point) {
                const auto to = sketch::target(alone, point, reach);
                return to && to->rule != "lock";
            }))
            continue; // a name takes time, and every move of the pointer asks
        const auto name = found.body->name_of(kernel::Part::edge, edges[i], feature);
        if (!name)
            continue;
        edge.source = source_of(*name);
        edge.source->hole = (*shadows)[i].hole;
        edge.source->part = found.body->part;
        edge.source->seen = looks_of(*found.body, *edge.source);
        outline.push_back(std::move(edge));
    }
    std::stable_partition(outline.begin(), outline.end(), [](const auto &one) { return one.kind == sketch::Kind::line; });
    return outline;
}

} // namespace core::attach
