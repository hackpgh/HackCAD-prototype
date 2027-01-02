/**
 * @file
 * The heights that somebody measured on the copper before a shallow cut, as a setup of a job keeps them (R-CAM-037). They count for one
 * zero, blank, machine and side; after a change of these they are dropped, and until they are measured again there is no G-code.
 */
#pragma once

#include "core/cam/height_doubt.h"
#include "core/cam/surface_map.h"
#include "core/cutting/pieces.h"
#include "core/json.h"
#include "core/units.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::cam {

struct Job;
struct Machine;
struct Setup;
struct Workpiece;

/** The grid nobody changed yet, and how small and how large it can be (R-CAM-037 C1). */
inline constexpr int USUAL_COLUMNS = 5, USUAL_ROWS = 3, FEWEST_POINTS = 2, MOST_POINTS = 20;
/** A height farther from the zero is a mistake, in mm (C7). */
inline constexpr double FARTHEST_HEIGHT = 1.5;
/** How far a point of a file may be from its place in the grid, in mm (C7). */
inline constexpr double GRID_GIVES = 0.5;
/** A grid is at least this large each way, in mm, so that neighbours never lie on one spot. */
inline constexpr double SMALLEST_GRID = 2;

/** The measured heights of a setup. */
struct HeightMap {
    bool on = false;
    int columns = USUAL_COLUMNS, rows = USUAL_ROWS;
    cutting::Box area = {};                          ///< In the coordinates of the setup; empty while nothing is measured.
    std::vector<std::optional<double>> heights = {}; ///< By the numbers of the points, in mm over the zero; empty while nothing is measured.
    json::Object measured_for = {};                  ///< stamp_of() its job and setup, and what `take_place()` adds.
    std::vector<std::optional<double>> inches = {};  ///< What was entered for a point when that was in inches; empty when nothing was.
    std::vector<std::size_t> confirmed = {};         ///< The places of points that were asked about and that somebody confirmed, in order (C22).
    bool unit_confirmed = false;                     ///< That they were read in another unit than the machine's was confirmed.
    bool whole_confirmed = false;                    ///< That they are so far from 0, at the zero or anywhere, was confirmed.
    std::string dropped = {};                        ///< Why there are no heights any more, in a sentence.
    json::Object unknown = {};

    std::size_t size() const { return static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows); }
    std::size_t count() const;
    bool complete() const { return count() == size(); }
    /** Whether there is anything to keep in a file. */
    bool is_set() const;
    /** Takes the heights away, for a reason or for none. */
    void clear(std::string why = {});
    /** Some height is another one now: whatever was confirmed has to be looked at again. */
    void forget_confirmed();
};

json::Value to_json(const HeightMap &map);
// trace: R-CAM-037.C24
/** A map that cannot be read as it was written is on and has no heights: then no file is written until somebody decides. */
HeightMap height_map_of(const json::Value &value);
HeightMap unreadable_map();

/** What the heights of a setup depend on that the job itself says: machine, zero, blank, side and workholding. */
json::Object stamp_of(const Job &job, const Setup &setup);

// trace: R-CAM-037.C12
/** Drops the heights of each setup whose zero, blank, machine or side is not what it was when they were measured. */
void drop_old_heights(Job &job);

/** The blank as it lies in its setup, and the machine by what turns its readings into heights: what the job does not say itself. */
std::string place_key(const Workpiece &piece);
std::string reading_key(const Machine &machine);
/** What of the machine a question needs, for `measured_for`: its unit, and what its Z shows for 1 mm. */
json::Object reading_stamp(const Machine &machine);

/** Why heights cannot be used in a setup at all: its Z zero is not on the copper; empty when they can. */
std::string zero_fault(const Workpiece &piece, Units units);

/** Around the ways of all isolations of a setup, as a grid needs it: rounded up to 0.01 mm and at least SMALLEST_GRID each way. */
cutting::Box grid_area(const cutting::Box &cut);

/** What stands at the machine for a height over the zero, and the other way round: the scale and the direction of its Z axis. */
double reading_of(double height, const Machine &machine);
double height_of(double reading, const Machine &machine);

/** What is wrong with the height of a point, such as `Point 7 is 2.4 mm low. Measure it again.`; empty when nothing is (C7). */
std::string height_fault(std::size_t point, double height, Units units);

// trace: R-CAM-037.C22
/** All that is asked about the heights, the unit first; and what of it nobody confirmed. No file is written before all of it is answered. */
std::vector<Question> questions_of(const HeightMap &map);
std::vector<Question> open_questions(const HeightMap &map);
/** A question in words, with the heights it is about as they were entered, and what to do. */
std::string question_text(const HeightMap &map, const Question &question, Units units);
/** The first of them in words, and how many more there are. */
std::string questions_text(const HeightMap &map, const std::vector<Question> &questions, Units units);
/** Notes that somebody said that what is asked about is right. */
void confirm(HeightMap &map, const Question &question);

// trace: R-CAM-037.C6, R-CAM-037.C7
/**
 * Reads a file with X, Y and Z in each line, as a machine in mm or inches gives them, into the heights of a grid. All of its points have
 * to be there, each once; otherwise it says which one is wrong.
 */
std::variant<std::vector<double>, std::string> heights_in(std::string_view text, const cutting::Box &area, int columns, int rows, const Machine &machine, bool inches, Units units);

/** What an isolation follows: nothing while the map is off, the surface, or a sentence that says why there is no G-code with it. */
struct Levelling {
    std::optional<Surface> surface = {};
    std::string problem = {};
};
// trace: R-CAM-037.C11, R-CAM-037.C12
Levelling levelling_of(const Job &job, const Setup &setup, const Workpiece &piece, Units units);

} // namespace core::cam
