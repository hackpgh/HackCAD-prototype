/**
 * @file
 * The first tables of screw and insert sizes (R-FEAT-016 C2). The standards are assumed, because the sources name no
 * table: clearance holes after ISO 273 medium and the US normal fit, tap drills nominal less pitch.
 */
#include "core/features/hole_sizes.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

namespace features {
namespace {

constexpr double INCH = 25.4;

const char *const METRIC = "ISO 273 medium clearance; counterbore ISO 4762 head + 0.5 mm, k + 0.2 mm; flat head ISO 10642 "
                           "(M2, M2.5 ISO 7046); tap drill nominal less pitch (assumed)";
const char *const UNIFIED = "US normal fit clearance; counterbore ASME B18.3 head + 0.5 mm, H + 0.2 mm; flat head ASME B18.6.3; "
                            "tap drill nominal less pitch (assumed)";
const char *const INSERTS = "Typical heat-set inserts for printed parts: hole and length (assumed)";

HoleSize metric(const char *id, double nominal, double pitch, double clearance, double socket, double height, double flat) {
    return {.id = id, .label = id, .insert = false, .inch = false, .nominal = nominal, .pitch = pitch, .clearance = clearance,
            .head = socket + 0.5, .head_depth = height + 0.2, .flat_head = flat, .sink_angle = 90, .tap_drill = nominal - pitch,
            .source = METRIC};
}

/** Sizes in inches, as the tables give them; `threads` per inch. */
HoleSize unified(const char *id, double nominal, double threads, double clearance, double socket, double height, double flat) {
    const double pitch = INCH / threads;
    return {.id = id, .label = id, .insert = false, .inch = true, .nominal = nominal * INCH, .pitch = pitch,
            .clearance = clearance * INCH, .head = socket * INCH + 0.5, .head_depth = height * INCH + 0.2,
            .flat_head = flat * INCH, .sink_angle = 82, .tap_drill = nominal * INCH - pitch, .source = UNIFIED};
}

HoleSize insert(const char *screw, const char *label, double nominal, double pitch, double hole, double length, bool inch) {
    return {.id = std::string("insert-") + screw, .label = label, .insert = true, .inch = inch, .nominal = nominal,
            .pitch = pitch, .clearance = hole, .head = length, .head_depth = 0, .flat_head = 0, .sink_angle = 0,
            .tap_drill = nominal - pitch, .source = INSERTS};
}

} // namespace

const std::vector<HoleSize> &hole_sizes() {
    static const std::vector<HoleSize> all{
        metric("M2", 2, 0.4, 2.4, 3.8, 2, 4.4),
        metric("M2.5", 2.5, 0.45, 2.9, 4.5, 2.5, 5.5),
        metric("M3", 3, 0.5, 3.4, 5.5, 3, 6.72),
        metric("M4", 4, 0.7, 4.5, 7, 4, 8.96),
        metric("M5", 5, 0.8, 5.5, 8.5, 5, 11.2),
        metric("M6", 6, 1, 6.6, 10, 6, 13.44),
        metric("M8", 8, 1.25, 9, 13, 8, 17.92),
        unified("#4", 0.112, 40, 0.1285, 0.183, 0.112, 0.225),
        unified("#6", 0.138, 32, 0.1495, 0.226, 0.138, 0.279),
        unified("#8", 0.164, 32, 0.177, 0.270, 0.164, 0.332),
        unified("#10", 0.190, 24, 0.201, 0.312, 0.190, 0.385),
        unified("1/4", 0.250, 20, 0.266, 0.375, 0.250, 0.507),
        insert("M2", "M2 insert", 2, 0.4, 3.2, 4, false),
        insert("M2.5", "M2.5 insert", 2.5, 0.45, 3.6, 4, false),
        insert("M3", "M3 insert", 3, 0.5, 4, 5.7, false),
        insert("M4", "M4 insert", 4, 0.7, 5.6, 8.1, false),
        insert("M5", "M5 insert", 5, 0.8, 6.4, 9.5, false),
        insert("1/4", "1/4-20 insert", 0.25 * INCH, INCH / 20, 8, 12.7, true),
    };
    return all;
}

const HoleSize *hole_size(std::string_view id) {
    const auto &all = hole_sizes();
    const auto found = std::find_if(all.begin(), all.end(), [&](const HoleSize &size) { return size.id == id; });
    return found == all.end() ? nullptr : &*found;
}

const HoleSize *matching_size(std::string_view id, bool insert) {
    const std::string_view screw = id.starts_with("insert-") ? id.substr(7) : id;
    return hole_size(insert ? "insert-" + std::string(screw) : std::string(screw));
}

std::string thread_name(const HoleSize &size) {
    if (!size.inch) {
        auto pitch = std::to_string(size.pitch);
        pitch.erase(pitch.find_last_not_of('0') + 1);
        if (pitch.back() == '.')
            pitch.pop_back();
        return "M" + size.id.substr(size.id.find('M') + 1) + "\u00D7" + pitch;
    }
    const long per_inch = std::lround(25.4 / size.pitch);
    // The library names a fine thread by its number of threads too, such as `1/4-28`.
    const auto dash = size.id.find('-');
    return size.id.substr(0, dash) + "-" + std::to_string(per_inch) + (dash == std::string::npos ? " UNC" : " UNF");
}

} // namespace features
