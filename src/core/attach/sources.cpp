#include "core/attach/sources.h"

#include "core/attach/attachment.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <utility>

namespace core::attach {
namespace {

/** How many steps of a part are built. */
std::size_t built(const Part &part) { return part.marker ? std::min(*part.marker, part.features.size()) : part.features.size(); }

/** The first step that is not the same as before, or that is built only now. */
std::size_t first_change(const Model &before, const Part &was, const Model &after, const Part &is) {
    const bool sizes = before.parameters != after.parameters;
    std::size_t i = 0;
    const auto both = std::min(was.features.size(), is.features.size());
    while (i < both && was.features[i] == is.features[i] && !(sizes && !is.features[i]->formulas.empty()))
        ++i;
    if (i == both && was.features.size() == is.features.size())
        i = is.features.size();
    return built(is) > built(was) ? std::min(i, built(was)) : i;
}

} // namespace

Sources::Sources(const Model &model, const Feature &sketch, Bodies now)
    : now_(std::move(now)), cut_(std::make_shared<const Model>(before_sketch(model, sketch))) {
    before_ = bodies_of(*cut_);
    own_ = part_of(*cut_, sketch.id);
}

std::shared_ptr<const Body> Sources::body(const std::string &feature) const {
    const auto then = cut_ && part_of(*cut_, feature) == own_ ? before_(feature) : nullptr;
    return then ? then : now_(feature);
}

std::shared_ptr<const Body> Sources::of(const PartName &edge) const {
    const auto then = body(edge.feature);
    return then && then->edge(edge) ? then : now_(edge.feature);
}

Changes::Changes(const Model &before, const Model &after) {
    for (const auto &part : after.parts) {
        for (std::size_t i = 0; i < part->features.size(); ++i)
            places_.emplace(part->features[i]->id, std::pair{parts_.size(), i});
        const auto was = std::find_if(before.parts.begin(), before.parts.end(), [&](const auto &one) { return one->id == part->id; });
        parts_.push_back(was == before.parts.end() ? Extent{0, 0, built(*part)}
                                                   : Extent{first_change(before, **was, after, *part), built(**was), built(*part)});
    }
}

bool Changes::reach(const std::string &body, const std::string &sketch) const {
    if (!shows(sketch))
        return false;
    const auto source = places_.find(body);
    const auto [own, step] = places_.at(sketch);
    if (source == places_.end() || step >= parts_[own].was_built)
        return true;
    const auto [other, made] = source->second;
    const auto &part = parts_[other];
    const bool is_before = other == own && made < step; // of a body made after the sketch every step counts
    return made < part.is_built && part.first < (is_before ? step : part.is_built);
}

bool Changes::shows(const std::string &sketch) const {
    const auto here = places_.find(sketch);
    return here != places_.end() && here->second.second < parts_[here->second.first].is_built;
}

} // namespace core::attach
