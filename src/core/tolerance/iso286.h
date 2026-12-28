/**
 * @file
 * The built-in table of ISO 286 fits (R-MACH-003): the limits of the holes and shafts that HackCAD offers, from
 * data/fits/iso-286.json, which names its source.
 */
#pragma once

#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::tolerance {

/** How far the largest and the smallest allowed size are from the size itself, in mm; below 0 for smaller. */
struct Deviations {
    double upper = 0, lower = 0;
};

/** A tolerance zone, such as `H7` for holes or `g6` for shafts, with its deviations in each range of sizes. */
struct Zone {
    std::string code;
    bool hole = false;
    std::vector<Deviations> ranges;
};

/** A hole and a shaft that go together, by what the fit is for (C5). */
struct Pair {
    std::string id;   ///< Such as `sliding`.
    std::string name; ///< Such as `Sliding`.
    std::string hole, shaft;
    std::string use;  ///< One line in plain words.
};

struct FitTable {
    std::string standard; ///< Such as `ISO 286-2`.
    std::string edition, link, checked;
    std::vector<double> over, up_to; ///< Of each range: above the one, up to and including the other, in mm (C2).
    std::vector<Zone> zones;         ///< Holes first.
    std::vector<Pair> pairs;         ///< From loose to tight.
};

const FitTable &fit_table();

/** The deviations of a zone for a size in mm, or a sentence that says why there are none (C7). */
std::variant<Deviations, std::string> deviations_of(std::string_view code, double size);

/** Whether a size in mm is in one of the ranges of the table. */
bool covered(double size);

/** Such as `Fits cover sizes above 0 and up to 120 mm`. */
std::string coverage();

/** The zone with a code; null when the table has none. */
const Zone *zone_of(std::string_view code);

/** The gap between a hole and a shaft; below 0 they overlap (C3). */
struct Gap {
    double smallest = 0, largest = 0;
};
Gap gap_of(const Deviations &hole, const Deviations &shaft);

} // namespace core::tolerance
