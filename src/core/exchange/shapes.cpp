#include "core/exchange/shapes.h"

#include "core/bodies.h"

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace core::exchange {

const std::array<Quality, 3> &qualities() {
    static constexpr std::array<Quality, 3> ALL{Quality{.id = "draft", .distance = 0.25, .angle = 30},
                                                Quality{.id = "normal", .distance = 0.1, .angle = 15},
                                                Quality{.id = "fine", .distance = 0.02, .angle = 5}};
    return ALL;
}

const Quality *find_quality(std::string_view id) {
    const auto &all = qualities();
    const auto *const found = std::find_if(all.data(), all.data() + all.size(), [id](const Quality &one) { return one.id == id; });
    return found == all.data() + all.size() ? nullptr : found;
}

std::vector<Source> sources(const Model &model, const eval::Results &built, const std::vector<std::string> &ids) {
    std::vector<Source> result;
    for (const auto &body : built.bodies) {
        if (!body.merged_into.empty() || std::find(ids.begin(), ids.end(), body.id) == ids.end())
            continue;
        Source one{.id = body.id, .name = body_name(model, body.id, body.name, body.part), .solid = {}, .problem = {}};
        if (body.up_to_date && body.solid)
            one.solid = body.solid;
        else
            one.problem = body.failed.empty() ? "It has no shape." : "The step " + body.failed + " failed.";
        result.push_back(one);
    }
    return result;
}

Ready make_ready(const Source &source, const Quality &quality) {
    Ready result{.id = source.id, .name = source.name, .problem = source.problem, .checked = {}};
    if (!source.solid)
        return result;
    // The quick mesher first; a face that it leaves open may close with the other.
    for (const bool quick : {true, false}) {
        const auto made = kernel::accurate_mesh(source.solid->shape, quality.distance, quality.angle, quick);
        result.problem = made ? "" : made.failure().reason;
        result.checked = made ? check_facets(made->mesh) : CheckedFacets{};
        if (made && result.checked.open.empty())
            break;
    }
    return result;
}

std::vector<const Ready *> closed(const std::vector<Ready> &bodies) {
    std::vector<const Ready *> result;
    for (const auto &body : bodies)
        if (body.problem.empty() && body.checked.open.empty())
            result.push_back(&body);
    return result;
}

} // namespace core::exchange
