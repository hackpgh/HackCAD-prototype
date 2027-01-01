/**
 * @file
 * The air-cut test of a machine (A-CAM-3, R-CAM-030): a file that draws a square and a circle in the air, and what follows from what
 * somebody measured. It is the test of a machine and proves its units, directions and scales; the dry run of a job (R-CAM-027) is
 * another thing and is due after it too.
 *
 * The file goes through the writer and the reader of the files of a job. Nobody knows yet which way the axes of the machine run and how far
 * it goes for a millimeter, so the file starts where the machine stands, moves each axis alone by 1 mm, then to 5 mm, and never goes as fast
 * as the machine can. Wherever somebody measures it holds until resume is pressed: a wait that ends by itself would meet a hand. The free room around that place is measured by hand: the travel in the profile may be as wrong as everything else.
 */
#pragma once

#include "core/cam/machine.h"
#include "core/cam/gcode_reader.h"
#include "core/cam/post_files.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::cam {

/** The sides of the square and the width of the circle, in mm. */
inline constexpr double AIR_SIDE = 50;
/** How deep the bit gets, over the zero, in mm; it goes sideways to and from there this much higher. */
inline constexpr double AIR_LOWEST = 10;
/** The highest feed, in mm/min. */
inline constexpr double AIR_FEED = 500;
/** What the machine has to be able to move for the test, in mm: 30 each way, for an axis that runs backwards or takes mm for inches goes 25.4 mm before somebody can stop it. */
inline constexpr std::array<double, 3> AIR_TRAVEL{60, 60, 60};
/** How far a length may be off and still be right, in mm: a ruler tells no less, so nothing smaller is ever corrected. */
inline constexpr double AIR_EXACT = 0.5;
/** The largest part of a side that a scale puts right; more than that is a wrong setting. */
inline constexpr double AIR_SCALED = 0.05;

/** Why there is no test file for a machine, in a sentence; nothing when there can be one (C2, C3). */
std::optional<std::string> refuse_air_cut(const Machine &machine);

/** How the names of all test files of a machine begin. */
std::string air_cut_stem(const Machine &machine);

/**
 * The test file, read back, or why there is none.
 * @param number tells this test from others: it is in the name and in the first line, and a report has to give it
 * @param date YYYY-MM-DD
 * @param version of HackCAD
 */
std::variant<NamedText, std::string> air_cut_file(const Machine &machine, const std::string &number, const std::string &date, const std::string &version);

/** What is wrong with a file of the test, if anything: whether it still has every move and every stop. */
std::optional<Fault> read_air_cut(const Machine &machine, std::string_view text);

/** What somebody saw and measured. */
struct AirReport {
    std::string number = {};                      ///< Of the test that was run.
    std::array<std::optional<bool>, 3> right_way{}; ///< Whether X, Y and Z moved the right way; nothing for one that nobody saw move.
    bool too_far = false;                         ///< Whether it went so much too far that somebody stopped it.
    std::optional<bool> round = {};
    double width = 0, depth = 0; ///< The sides of the square along X and Y, in mm; 0 when nobody could measure them.
    double height = 0;           ///< How far Z went up between stop 2 and stop 3, in mm; 0 as well.
};

/** What follows from a report. */
struct AirResult {
    enum class Outcome {
        confirmed,
        again, ///< Something was put right, or the circle was not round: a new test is due.
        units, ///< A length is so wrong that a setting is: nothing was scaled.
        refused, ///< The report is of no test, of another one, or of one with other values, or it lacks something.
    };
    Outcome outcome = Outcome::refused;
    std::vector<std::string> sentences = {};
    std::string failure = {}; ///< What was wrong, in a few words for others who use the machine: `X went the wrong way`.
};

/** Takes a report into the machine: turns axes round, corrects scales, and confirms the test only when nothing had to be put right (C4 to C7). */
AirResult report_air_cut(Machine &machine, const AirReport &report);

} // namespace core::cam
