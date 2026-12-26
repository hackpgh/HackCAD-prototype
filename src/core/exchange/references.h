/**
 * @file
 * The rule that a reference is not changed (R-XCH-008 C5): it is moved, hidden and removed, and nothing else.
 */
#pragma once

#include "core/commands.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <vector>

namespace core::exchange {

/** What a change that is refused for it says first. */
inline constexpr const char *REFERENCES_STAY = "References can't be changed";

/** The IDs of the bodies that are references. */
std::vector<std::string> references(const Model &model);

/** The IDs of the bodies that no file gets unless one is picked by hand: those with the process ref or bought (R-FAB-002 C1). */
std::vector<std::string> left_out(const Model &model);

/**
 * Why a change is refused: a step would then change a reference, copy one, or use the faces of one that has only triangles, and did
 * not before. A sketch on the face of an exact reference, or a length up to it, is allowed: neither changes it.
 */
std::optional<Refusal> refuse_changed_reference(const Model &before, const Model &after);

} // namespace core::exchange
