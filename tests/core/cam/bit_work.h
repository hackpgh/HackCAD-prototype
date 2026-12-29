// Bits as a space would have them, for the tests of the tool library, of feeds and of the choice of a bit.
#pragma once

#include "cam_work.h"
#include "core/cam/bit_library.h"
#include "core/cam/choice.h"
#include "core/cam/feeds.h"

#include <string>
#include <vector>

namespace cam_work {

/** A bit in inches; without a drawer it is one of the starter set that the space does not have. */
inline cam::Bit bit(const std::string &id, const std::string &type, double diameter, double reach, const std::string &drawer = {}) {
    cam::Bit result{.id = id, .name = id, .type = type, .unit = "in", .diameter = diameter, .cutting_length = reach, .reach = reach, .shank = diameter, .flutes = 2, .drawer = drawer};
    result.owner = drawer.empty() ? cam::BitOwner::built_in : cam::BitOwner::space;
    return result;
}
inline cam::Bit pointed(const std::string &id, const std::string &type, double diameter, double angle, const std::string &drawer = {}) {
    auto result = bit(id, type, diameter, diameter, drawer);
    result.angle = angle;
    return result;
}
/** An upcut flat bit with a chip load in mm. */
inline cam::Bit upcut(const std::string &id, double diameter, double reach, const std::string &drawer = {}) {
    auto result = bit(id, "flat", diameter, reach, drawer);
    result.flute = "upcut";
    return result;
}

/** The bits of R-CAM-006 TC-1. */
inline std::vector<cam::Bit> drawers() {
    return {upcut("quarter", 0.25, 25 / INCH, "B3"), upcut("eighth", 0.125, 0.5, "B4"), pointed("v60", "v_bit", 0.5, 60, "C1"), pointed("v90", "v_bit", 0.5, 90, "C2")};
}

/** The machine of R-CAM-007 TC-1. */
inline cam::Limits limits() { return {.feed_xy = 5000, .feed_z = 1000, .lowest = 10000, .highest = 30000}; }

/** A bit in mm with two flutes that takes off 0.05 mm of softwood at 18 000 rpm. */
inline cam::Bit feeder() {
    cam::Bit result{.id = "feeder", .name = "Feeder", .type = "flat", .diameter = 6, .cutting_length = 20, .reach = 25, .shank = 6, .flutes = 2};
    result.cutting["softwood"] = {.chip_load = 0.05, .depth_per_pass = 3, .speed = 18000};
    return result;
}

inline json::Array json_of(const std::vector<cam::Bit> &bits) {
    json::Array result;
    for (const auto &one : bits)
        result.push_back(cam::library_json(one));
    return result;
}

} // namespace cam_work
