/**
 * @file
 * Things that are joined one by one, and the shortest links that would join the rest: how the connections still open on a milled board
 * (R-ELEC-008) and on a proto board (R-ELEC-007 C2) are found.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace core::electronics {

/** Sets of things, by number from 0, each alone at first. */
class Sets {
public:
    explicit Sets(std::size_t count);
    /** The set a thing is in, named by one of its things. */
    std::size_t of(std::size_t one);
    /** Puts the set of `a` into that of `b`. */
    void join(std::size_t a, std::size_t b);

private:
    std::vector<std::size_t> m_over;
};

/** A place that belongs to a net: a pin, or a hole of a rail. */
struct End {
    std::string what;                 ///< Such as `U1.D2`.
    std::size_t set = 0;              ///< Those of one set are joined.
    std::optional<kernel::Point2> at; ///< None when it is not on the board.
};

/** Between two of the ends, by number. */
struct Link {
    std::size_t from = 0, to = 0;
};

/** How far apart two ends are; more than any board when one has no place. */
double length(const End &a, const End &b);

/** The links that join all sets, one fewer than there are sets, with the least length in all. */
std::vector<Link> shortest_links(const std::vector<End> &ends);

/** The same for any things, given by the set of each and how far apart two of them are. */
std::vector<Link> shortest_links(const std::vector<std::size_t> &sets, const std::function<double(std::size_t, std::size_t)> &apart);

} // namespace core::electronics
