/**
 * @file
 * The sets and the shortest tree over them.
 */
#include "core/electronics/links.h"

#include <cmath>
#include <cstddef>
#include <limits>
#include <numeric>
#include <optional>
#include <vector>

namespace core::electronics {

Sets::Sets(std::size_t count) : m_over(count) { std::iota(m_over.begin(), m_over.end(), std::size_t{0}); }

std::size_t Sets::of(std::size_t one) {
    while (m_over[one] != one)
        one = m_over[one] = m_over[m_over[one]];
    return one;
}

void Sets::join(std::size_t a, std::size_t b) { m_over[of(a)] = of(b); }

double length(const End &a, const End &b) {
    return a.at && b.at ? std::hypot(a.at->x - b.at->x, a.at->y - b.at->y) : std::numeric_limits<double>::max() / 2;
}

std::vector<Link> shortest_links(const std::vector<End> &ends) {
    std::vector<Link> links;
    if (ends.size() < 2)
        return links;
    // The nearest end that is not connected yet, one after the other, with all that is joined to it.
    std::vector<std::size_t> from(ends.size(), 0);
    std::vector<double> least(ends.size(), std::numeric_limits<double>::max());
    std::vector<bool> done(ends.size(), false);
    const auto take = [&](std::size_t set) {
        for (std::size_t now = 0; now < ends.size(); ++now) {
            if (done[now] || ends[now].set != set)
                continue;
            done[now] = true;
            for (std::size_t i = 0; i < ends.size(); ++i)
                if (!done[i] && ends[i].set != set)
                    if (const double away = length(ends[now], ends[i]); away < least[i]) {
                        least[i] = away;
                        from[i] = now;
                    }
        }
    };
    take(ends.front().set);
    while (true) {
        std::optional<std::size_t> next;
        for (std::size_t i = 0; i < ends.size(); ++i)
            if (!done[i] && (!next || least[i] < least[*next]))
                next = i;
        if (!next)
            return links;
        links.push_back({from[*next], *next});
        take(ends[*next].set);
    }
}

} // namespace core::electronics
