/**
 * @file
 * What is made to be in each other a little: a part held by a press fit, a screw in its thread, an insert in its hole, the screws of a
 * pocket-hole joint. The check for interference lists these apart, and says what each is (R-ASM-009 C3).
 */
#pragma once

#include "core/assembly/placed_parts.h"
#include "core/eval/plan.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace assembly {

/** Why one body may be in another. */
struct Meant {
    std::string why;             ///< As people read it, such as `Press fit` or `Screw in the thread of Hole 1`.
    std::optional<double> depth; ///< How deep, in mm; nothing when it goes right through.
    bool round = false;          ///< It holds for a ring round a hole, not for something flat that is pushed into a face.
};

/** Looks at the steps of bodies, and at what the library says of its parts, each once. */
class MeantOverlaps {
  public:
    explicit MeantOverlaps(const eval::Plan &plan) : plan_(plan) {}

    /** Every reason that the steps of either body give. */
    std::vector<Meant> between(const PlacedBody &a, const PlacedBody &b);

  private:
    /** What a library part is; `part` is empty for any other body. */
    struct Bought {
        std::string part, size;
        bool screw = false, insert = false, pressed = false;
        double thread = 0, outside = 0, hole = 0; ///< Of an insert, in mm.
    };
    const Bought &bought(const std::string &body);
    void of_steps(const PlacedBody &host, const PlacedBody &inside, std::vector<Meant> &all);

    const eval::Plan &plan_;
    std::map<std::string, Bought, std::less<>> known_;
};

} // namespace assembly
