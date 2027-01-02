/**
 * @file
 * The smooth surface through a grid of heights that a carving is made of (carved.h): cubic, with even spans and poles that lie where
 * an even slope comes out exactly. A point of it is a mean of up to four poles to each side, so that it never leaves their range.
 */
#pragma once

#include <array>
#include <cstddef>
#include <vector>

namespace kernel {

/** The degree along a side with so many poles: 3, and less with fewer than four. */
int spline_degree(std::size_t poles);

/** Where the poles lie along a side, from 0 to 1. */
std::vector<double> spline_places(std::size_t poles);

/** What a place along a side is a mean of: poles from `first` on. */
struct SplineShares {
    std::size_t first = 0;
    std::array<double, 4> shares{};
};

/** The shares of the poles at a place from 0 to 1. */
SplineShares spline_shares(std::size_t poles, double place);

} // namespace kernel
