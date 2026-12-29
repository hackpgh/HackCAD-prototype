/**
 * @file
 * Which placed parts touch another one and hang on nothing, so that HackCAD holds them by itself (R-ASM-006 C6).
 */
#pragma once

#include "core/model.h"

#include <functional>
#include <string>
#include <vector>

namespace assembly {

/** A part that touches another one that already hangs on the still one, or that others hang on. */
struct TouchingPair {
    std::string still, moving; ///< IDs of instances side by side.
};

/**
 * The pairs to join so that no part is loose that touches a held one, in every sub-assembly; each part is the moving one of at most one
 * pair. Parts that share volume, references, hidden parts and those whose automatic joint was deleted are passed over. What was found
 * so far when `stop` says so.
 */
std::vector<TouchingPair> loose_pairs(const core::Model &model, const std::function<bool()> &stop);

} // namespace assembly
