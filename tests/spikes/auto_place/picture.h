// A board of the spike as a small SVG, for the result note (R-ELEC-019 C6).
#pragma once

#include "spikes/auto_place/report.h"

#include <string>

namespace auto_place {

std::string picture(const Board &board, const Run &run);

} // namespace auto_place
