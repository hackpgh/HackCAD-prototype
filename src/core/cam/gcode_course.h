/**
 * @file
 * What the files of a job have to do, before a word of G-code is written: whoever writes them and whoever reads them back both start here
 * (R-CAM-024, R-CAM-026, R-CAM-027).
 */
#pragma once

#include "core/cam/gcode_template.h"
#include "core/cam/machine.h"
#include "core/cam/run_time.h"
#include "core/cam/simulation.h"

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace core::cam {

/** How long a file waits for a spindle to get to its speed or to stop, in seconds (R-CAM-024 C10, R-CAM-026 C2). */
inline constexpr double SPINDLE_WAIT = 3;

/** The first, short way of each axis in an air-cut test, in mm, its feed, in mm/min, and the wait after it, in seconds (R-CAM-030 C1). */
inline constexpr double AIR_FIRST = 1, AIR_FIRST_FEED = 10, AIR_FIRST_WAIT = 5;
/** The second way, which is measured before anything goes farther, and the height at which the test goes sideways, in mm over the zero. */
inline constexpr double AIR_SECOND = 5, AIR_HIGH = 25, AIR_SECOND_FEED = 60;

/** A move at the beginning of an air-cut test, of one axis alone. */
struct AirMove {
    std::size_t axis;
    double to;       ///< In mm from the zero.
    double feed;     ///< In mm/min.
    double wait = 0; ///< In seconds, after it.
    int stop = 0;    ///< The stop after it, at which somebody has to press resume; 0 for none.
};

// trace: R-CAM-030.C1
/**
 * How an air-cut test begins, before anybody knows whether the machine takes a millimeter for a millimeter. Whoever writes the file, reads
 * it back or tells somebody what it does starts from here. Until stop 1 a length may be 30 times too far and still stay 30 mm from the
 * zero (taken for inches it is 25.4 times), and until stop 2 six times: what went farther than 6 mm there would leave that room later on.
 */
inline constexpr std::array<AirMove, 7> AIR_BEGINNING{{{.axis = 2, .to = AIR_FIRST, .feed = AIR_FIRST_FEED, .wait = AIR_FIRST_WAIT},
                                                       {.axis = 0, .to = AIR_FIRST, .feed = AIR_FIRST_FEED, .wait = AIR_FIRST_WAIT},
                                                       {.axis = 1, .to = AIR_FIRST, .feed = AIR_FIRST_FEED, .wait = AIR_FIRST_WAIT, .stop = 1},
                                                       {.axis = 2, .to = AIR_SECOND, .feed = AIR_SECOND_FEED},
                                                       {.axis = 0, .to = AIR_SECOND, .feed = AIR_SECOND_FEED},
                                                       {.axis = 1, .to = AIR_SECOND, .feed = AIR_SECOND_FEED, .stop = 2},
                                                       {.axis = 2, .to = AIR_HIGH, .feed = AIR_SECOND_FEED, .stop = 3}}};

/** The moves that go into one file. */
struct FilePart {
    std::size_t setup = 0;            ///< Its place in the program.
    std::size_t first = 0, last = 0;  ///< From this step up to, but not with, that one.
    int number = 1;                   ///< Among the files of its setup.
};

/** A whole job on its way to files. What it refers to has to stay. */
struct Course {
    const Program &program;
    const std::vector<Step> &steps;
    const Machine &machine;
    bool dry_run = true;
    std::string name = {}; ///< What the template gets for `{program_name}`, in plain letters.
    /** The test of a machine that nobody knows yet (air_cut.h), a dry run at its own heights: it begins with the moves of AIR_BEGINNING, and also the ways to it go at its feed, never as fast as the machine can. */
    bool air_cut = false;
    /** What stands beside a stop for another bit that comes before a cut along measured heights: where Z may be set again (height_spot.h). */
    std::string same_spot = {};

    const Planned &operation(const Step &step) const { return program.setups[step.setup].operations[step.operation]; }
    bool by_hand() const { return machine.control != "gcode"; }
};

/** The files of a job: one for each setup, or for each stretch that one bit cuts (R-CAM-026 C1). */
std::vector<FilePart> parts_of(const Course &course);

/** The numbers of the bits that a file needs, in the order they are fitted. */
std::vector<int> bits_in(const Course &course, const FilePart &part);

/** The deepest that the bit gets in a setup, in its coordinates and without the height of a dry run. */
double lowest_in(const Course &course, std::size_t setup);

// trace: R-CAM-027.C1
/** How much higher everything is in a dry run: then the lowest move is where the bit otherwise goes sideways. 0 when it is none. */
double raise_of(const Course &course, std::size_t setup);

/** How far the machine has to move along Z for a setup, from its lowest place or the zero up to the height for going sideways, in mm. */
double height_needed(const Course &course, std::size_t setup);

/** The place in the program of the operation whose bit a step uses says which bit that is: whether two steps use the same one. */
bool same_bit(const Course &course, const Step &one, const Step &other);

/** The lines that ask somebody to switch the spindle, for a machine that cannot do it itself (R-CAM-026 C11, R-CAM-027 C3). */
std::string on_by_hand(double speed);
std::string off_by_hand();
std::string left_off();
/** The line of a stop of an air-cut test: it says which way the machine moves once somebody presses resume. */
std::string air_stop(int stop);

/** What the places of a template are filled in with before an operation. */
Places places_for(const Course &course, const Planned &operation, const std::string &height);

} // namespace core::cam
