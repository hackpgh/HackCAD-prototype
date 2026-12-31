#include "core/assembly/placings.h"

#include "core/assembly/instances.h"

#include <cstddef>
#include <string>

namespace assembly {

Placings::Placings(const core::Model &model) : placed_(!model.instances.empty()) {
    for (const auto &leaf : leaves(model)) {
        if (leaf.missing)
            continue;
        seen_.insert(leaf.instance->source);
        if (!leaf.reference)
            ++count_[leaf.instance->source];
    }
}

std::size_t Placings::of(const std::string &part) const {
    const auto found = count_.find(part);
    return !placed_ ? 1 : found == count_.end() ? 0 : found->second;
}

} // namespace assembly
