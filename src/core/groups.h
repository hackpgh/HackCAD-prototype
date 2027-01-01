/**
 * @file
 * Things that are put into groups two by two.
 */
#pragma once

#include <algorithm>
#include <cstddef>
#include <numeric>
#include <vector>

namespace core {

/** Groups that grow together: what is joined with something is in one group with all that was joined with it. */
class Groups {
  public:
    explicit Groups(std::size_t count) : up_(count) { std::iota(up_.begin(), up_.end(), std::size_t{0}); }

    /** The first thing of the group that `one` is in. */
    std::size_t of(std::size_t one) {
        while (up_[one] != one)
            one = up_[one] = up_[up_[one]];
        return one;
    }

    void join(std::size_t one, std::size_t other) {
        const auto first = of(one), second = of(other);
        up_[std::max(first, second)] = std::min(first, second);
    }

  private:
    std::vector<std::size_t> up_;
};

} // namespace core
