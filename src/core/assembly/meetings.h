/**
 * @file
 * What two bodies have in common where they stand: how far they are apart, or what volume they share and in which pieces. The check
 * for interference (R-ASM-009) and that of a motion (R-MOT-009) ask here, so that both mean the same by a clash.
 */
#pragma once

#include "core/assembly/interference.h"
#include "core/assembly/meant.h"
#include "core/assembly/placed_parts.h"
#include "core/eval/evaluator.h"
#include "core/kernel/kernel.h"

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

namespace assembly {

/** One closed piece of what two bodies share. */
struct Piece {
    double thickness = 0; ///< In the middle, in mm: twice its volume for its surface, which is right for a thin one.
    bool flat = false;    ///< Whether its largest face is.
};

/** What two shapes that stand like this to each other have in common. */
struct Meeting {
    std::optional<double> gap; ///< 0 when they touch or share volume; nothing when the kernel could not tell.
    double volume = 0;
    std::vector<Piece> pieces;
    std::shared_ptr<const kernel::Mesh> mesh; ///< In the axes of the first.
};

/** Why an overlap is meant; empty when no reason reaches as deep as it goes. */
std::string why_meant(const Meeting &meeting, const std::vector<Meant> &reasons);

/** The shortest way between two boxes; 0 when they meet. */
double apart(const Box &a, const Box &b);
/** The middle of what lies between two boxes, or of what they share. */
Vec3 between(const Box &a, const Box &b);

/** Remembers how shapes meet, so that parts that stand to each other as others do are worked out once. */
class Meetings {
  public:
    const Meeting &of(const PlacedBody &a, const PlacedBody &b);

  private:
    using Key = std::tuple<const eval::Solid *, const eval::Solid *, std::array<long long, 12>>;
    std::map<Key, Meeting> known_;
};

Pair pair_of(const PlacedBody &a, const PlacedBody &b);
Overlap overlap_of(const PlacedBody &a, const PlacedBody &b, const Meeting &meeting);

/** The bodies that can be compared; the others go into `unchecked` with the reason. They point into `parts`. */
std::vector<const PlacedBody *> comparable(const PlacedParts &parts, bool references, std::vector<Unchecked> &unchecked);
/** Two bodies that the kernel cannot compare. */
Unchecked not_compared(const PlacedBody &a, const PlacedBody &b);

} // namespace assembly
