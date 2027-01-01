// The body of a jumper in the 3D view: a bent wire, or a 0 ohm resistor on its leads (R-ELEC-018 C11).
#pragma once

#include "core/electronics/board.h"
#include "core/electronics/layout.h"
#include "core/kernel/kernel.h"

#include <string>

namespace core::electronics {

/** A jumper as it is built: along x from its first hole, and up from the face of the board it lies on. */
struct JumperForm {
    double length = 0;    ///< Between its holes.
    double thickness = 0; ///< Of the board, which its legs go through.
    bool resistor = false;
    Spot at;              ///< Its first hole, and its side.
    double rotation = 0;  ///< In degrees, as a part on that side is turned.
};
JumperForm form_of(const Layout &layout, const Jumper &jumper);

/** How high it stands over the face that it lies on. */
double height_of(const JumperForm &form);

kernel::Result<kernel::Shape> body_of(const JumperForm &form, const std::string &step);

} // namespace core::electronics
