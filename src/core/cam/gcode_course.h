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

#include <cstddef>
#include <string>
#include <vector>

namespace core::cam {

/** How long a file waits for a spindle to get to its speed or to stop, in seconds (R-CAM-024 C10, R-CAM-026 C2). */
inline constexpr double SPINDLE_WAIT = 3;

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

/** What the places of a template are filled in with before an operation. */
Places places_for(const Course &course, const Planned &operation, const std::string &height);

} // namespace core::cam
