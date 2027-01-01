/**
 * @file
 * The simulation of a job: every move of every operation cuts a blank of cells, and what goes wrong on the way is found (R-CAM-020). It
 * works on the processor alone, so that it finds the same on every computer.
 */
#pragma once

#include "core/cam/part_heights.h"
#include "core/cam/stock_field.h"
#include "core/cam/toolpath.h"
#include "core/units.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** How far the bit and its holder have to keep from a clamp, in mm (C6). */
inline constexpr double KEEP_OFF = 2;

/** Something that stands on the machine: a clamp, a jaw or a registration pin, in the coordinates of a setup. */
struct Obstacle {
    Box box;
    std::string name;
    double radius = 0;      ///< Of a round one, in the middle of its box; 0 for a box.
    double keep = KEEP_OFF; ///< How far the bit and its holder have to keep from it, in mm.
};

/** An operation with its path. */
struct Planned {
    std::string id, name, type;
    Bit bit;
    Toolpath path;
    std::optional<double> lowest = {}; ///< As deep as its tip may go into the board under the blank, in the coordinates of the setup.
    int tool = 1;                      ///< The number of its bit in the job.
};

/** A round hole whose width is measured in the blank after a setup, in the coordinates of that setup (SCR-CAM-03 E6). */
struct Measured {
    std::string name;
    double asked = 0;
    cutting::Point at = {};
    double level = 0; ///< Where its width is measured.
};

/** A setup with everything that the simulation has to know of it. */
struct PlannedSetup {
    std::string id, name;
    Frame frame;
    std::vector<std::string> notes = {}; ///< What `notes_of()` says of its blank.
    std::string doubt = {};              ///< Why nobody can say how thick the blank is; empty when it is known.
    std::vector<Obstacle> obstacles = {};
    std::string unheld = {};             ///< Why the distance to what holds the blank cannot be checked, or not fully; empty when it can.
    std::vector<Planned> operations = {};
    std::vector<Measured> measured = {};
    std::vector<std::string> unknown = {}; ///< What else nobody can tell about it.
};

/** What a simulation starts from. */
struct Program {
    Box blank;
    kernel::Mesh part;                      ///< In the coordinates of the model.
    double inexact = 0;                     ///< How far its triangles may lie beside a curved face, in mm.
    std::optional<kernel::Mesh> cast = {};  ///< The blank itself, when it is a body and no box.
    std::vector<PlannedSetup> setups;
    Limits limits;
    std::array<std::optional<double>, 3> travel = {};
    std::optional<double> acceleration = {}; ///< In mm/s².
    std::string machine;
    Units units = Units::mm;
};

/** What can go wrong. */
enum class Trouble { gouge, uncut, rapid, too_short, clamp, travel };

/** What a cut goes into when it takes the edge of a trace: Finding::what. */
inline constexpr const char *INTO_COPPER = "copper";

struct Finding {
    Trouble kind = Trouble::gouge;
    std::size_t setup = 0, operation = 0; ///< Their places in the program.
    int move = 0;                         ///< Its number within the setup, from 1.
    double moment = 0;                    ///< When that move ends, in seconds from the start of the job.
    kernel::Vec3 at = {};                 ///< Where it is worst, in the model.
    Box around = {};                      ///< All of the place, in the model.
    double size = 0;                      ///< How deep, how much too short, how near or how much too far, in mm.
    Section section = Section::bit;
    std::string what = {};                ///< The name of a clamp, a pin or an axis, or `board`: two of them are two findings.
    std::string text = {};                ///< Such as `1 mm too deep`.
};

/** Something to know that is no problem, or that the simulation cannot tell. */
struct Remark {
    std::string setup = {}, operation = {}; ///< Their IDs; empty for all of the job.
    std::string text;
};

/** The size of a hole or a floor as it was cut. */
struct Finished {
    std::string setup, name;
    double reached = 0, asked = 0;
    bool off = false; ///< By more than DEEP.
};

/** From here on something counts as cut into the part or left over, in mm (R-CAM-020 C1, C2). */
inline constexpr double DEEP = 0.1;
/** The side of a cell that every move is checked with, in mm (C9). */
inline constexpr double CHECKED = 0.1;
struct Step;
class Playback;

struct Settings {
    double cell = CHECKED;
    /** The most room that the cells may take, in bytes; a job that needs more is not simulated. */
    std::size_t most = std::size_t{3} << 30U;
    std::function<void(double)> progress = {}; ///< How much of it is done, from 0 to 1.
    std::function<bool()> stop = [] { return false; };
};

/** What came out. */
struct Simulation {
    enum class Outcome { passed, findings, not_simulated };
    Outcome outcome = Outcome::not_simulated;
    std::string reason = {}; ///< Why it was not simulated.
    std::vector<Finding> findings = {}; ///< In the order of the cuts.
    std::vector<Remark> notes = {};
    std::vector<Remark> unknown = {}; ///< What nobody checked.
    std::vector<Finished> finished = {};
    std::vector<Step> steps = {};
    std::shared_ptr<Playback> playback = {};
};

/** Simulates all of a program. It never throws: what goes wrong is the reason that it was not simulated (C12). */
Simulation simulate(const Program &program, const Settings &settings = {});

/** Finds what the operations of a setup should have taken away and is still there (C2), and measures its floors. */
void find_uncut(Simulation &result, const Program &program, std::size_t setup, const Stock &stock, PartHeights &part);

/** Adds a finding, or makes the one that is there already larger when it is the same trouble of the same operation within 10 mm. */
void add_place(std::vector<Finding> &findings, Finding one);
/** Makes a box hold a point. */
void widen(Box &box, const kernel::Vec3 &point);

} // namespace core::cam
