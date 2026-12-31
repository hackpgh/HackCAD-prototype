// The bits that make holes, for the tests of what they cut and of which one is chosen.
#pragma once

#include "one_cut.h"

#include <optional>
#include <string>

namespace cam_work {

/** A bit in mm that makes holes. */
inline cam::Bit round_bit(const std::string &type, double diameter, double reach, std::optional<double> angle = {}) {
    auto result = flat(diameter, reach);
    result.type = type;
    result.angle = angle;
    result.centre_cutting = false;
    for (auto &[material, cutting] : result.cutting)
        cutting.depth_per_pass.reset();
    return result;
}
inline cam::Bit drill(double diameter, double reach = 40) { return round_bit("drill", diameter, reach, 118); }
inline cam::Bit tap(double diameter, double pitch) {
    auto result = round_bit("tap", diameter, 40);
    result.pitch = pitch;
    // Nobody publishes how fast a tap turns.
    for (auto &[material, cutting] : result.cutting)
        cutting.speed.reset();
    return result;
}
inline json::Object at_speed(double rpm) { return {{"spindleSpeed", num(rpm)}}; }

/** The size and the depth of a hole, as `hole()` takes them. */
inline std::string custom(double diameter) { return R"("custom","diameter":)" + std::to_string(diameter); }
inline std::string deep(double depth) { return R"("depth":)" + std::to_string(depth); }

} // namespace cam_work
