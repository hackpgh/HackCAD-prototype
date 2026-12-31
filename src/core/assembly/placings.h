/**
 * @file
 * How often each part of a project is made (R-ASM-010 C10): the one rule for every list and file that gives a quantity. While nothing is
 * placed, each part is made once; else as often as it stands in the project, through all sub-assemblies, copies of a mirror or a pattern
 * included. A reference is not made. Hidden ones count: what is hidden is made all the same.
 */
#pragma once

#include "core/model.h"

#include <cstddef>
#include <functional>
#include <map>
#include <set>
#include <string>

namespace assembly {

class Placings {
  public:
    explicit Placings(const core::Model &model);

    /** Whether the assembly says how often: else each part of the project is made once. */
    bool placed() const { return placed_; }
    /** How often a part is made; 0 for one that is not placed or only a reference. */
    std::size_t of(const std::string &part) const;
    /** Whether a part stands nowhere, not as a reference either, so that somebody may have forgotten it. */
    bool forgotten(const std::string &part) const { return placed_ && !seen_.contains(part); }

  private:
    bool placed_;
    std::map<std::string, std::size_t, std::less<>> count_;
    std::set<std::string, std::less<>> seen_;
};

} // namespace assembly
