/**
 * @file
 * Machine profiles (M-CAM-1, R-CAM-004, A-PROF-1): what a router or mill can do, as data. One is built in, from `data/machines`; a space
 * adds or replaces it with files in `machines` of its shared folder, and a member with files in `machines` of their own folder. Files are
 * only read. A value that is missing or cannot be right does not make a file faulty: the machine is there and is not ready, and the value
 * is named, so that somebody can fill it in.
 *
 * File: `id`, `name`, `travel` (`x`, `y`, `z` in mm), `maxFeed` (`xy` and `z` in mm/min), `spindle` (`lowest` and `highest` in rpm, `control`:
 * `gcode` or `hand`), `units` (`mm` or `in`), `fileMode` (`setup` or `bit`: one file for each), `zRemeasure` (`bitsetter`, `probe` or
 * `hand`), `bitsetter`, `probe`, `tapping`, `axes` (by axis `direction`, 1 or -1, and `scale`, see Axis), `template` (`name`, `extension` and the
 * `blocks` of G-code; `controller`, which is `grbl` or missing, and `commands`, further ones that it takes), `bitsetterStart` (`gcode` or
 * `controller`), `origins` (by value: `origin`, which is `measured`, `published` or `not_set`, `source`, `link` and `date`) and
 * `airCut` (`outstanding` or `confirmed`; missing when nobody asked for one).
 */
#pragma once

#include "core/json.h"
#include "core/profiles.h"

#include <array>
#include <chrono>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::cam {

/** Whose word counts for a machine. */
enum class MachineOwner { built_in, space, member };

/** Where a value comes from (R-CAM-004 C1). */
struct Origin {
    std::string origin; ///< `measured`, `published` or `not_set`.
    std::string source;
    std::string link;
    std::string date; ///< YYYY-MM-DD.
};

/**
 * One axis: which way it runs, and the factor that puts its lengths right. The file tells it the wanted length times the scale: an axis that
 * goes only 98 mm when it is told 100 needs 100/98.
 */
struct Axis {
    double direction = 1;
    double scale = 1;
};

/** The G-code around the cuts, by the names of the blocks (R-CAM-025 C1). */
struct Template {
    std::string name;
    std::string extension;
    std::map<std::string, std::string, std::less<>> blocks;
    std::string controller = {};            ///< `grbl`, or empty: then only what every controller takes.
    std::vector<std::string> commands = {}; ///< Further ones that somebody knows it takes, such as `M6`.
};

/** A number of a machine: nothing when the file has none, and not a number when what it has is none. */
using Value = std::optional<double>;

/** A machine. */
struct Machine {
    std::string id;
    std::string name;
    std::array<Value, 3> travel = {}; ///< Along X, Y and Z in mm.
    Value feed_xy = {}, feed_z = {};  ///< The highest, in mm/min.
    Value acceleration = {};          ///< How fast it gets faster along each axis, in mm/s²; nothing when nobody said (R-CAM-021 C3).
    Value lowest = {}, highest = {};  ///< The speeds of the spindle in rpm.
    std::string control = "hand";     ///< Who starts the spindle: `gcode` or `hand`.
    std::string units = "mm";         ///< Of its G-code.
    std::string file_mode = "setup";  ///< `setup` or `bit`.
    std::string z_remeasure = {};     ///< How the height is found again after a bit change: `bitsetter`, `probe` or `hand`; empty when nobody said.
    std::string bitsetter_start = {}; ///< Who starts the bitsetter: the block for a bit change (`gcode`) or the `controller`; empty when nobody said.
    bool bitsetter = false, probe = false, tapping = false;
    std::array<Axis, 3> axes = {};
    Template dialect = {};
    std::map<std::string, Origin, std::less<>> origins = {};
    std::string air_cut = {}; ///< `outstanding`, `confirmed`, or empty when nobody asked for one.
    MachineOwner owner = MachineOwner::built_in;
    std::string file = {}; ///< Its name without the folder; empty for the built-in one.
};

/** A value that keeps a machine from being ready (R-CAM-004 C8). */
struct Blocker {
    std::string name;   ///< Such as `travel X` or `bit-change block`.
    std::string reason; ///< `missing`, or what is wrong with it, such as `must be over 0`.
};

/** All values that block it, in the order of a form; none when the machine is ready. Worked out each time (R-CAM-004 C2 to C5, C8). */
std::vector<Blocker> blockers(const Machine &machine);

/** Those as a line shows them: `travel missing`, `travel X missing and 2 more`; empty for none. */
std::string short_text(const std::vector<Blocker> &blocking);

/** All machines, and what was wrong with the files. */
struct Machines {
    std::vector<Machine> machines; ///< The built-in one first.
    std::vector<FaultyFile> faulty;
    bool reached = true; ///< False when the space folder did not answer in time.
};

/** The built-in machine, changed and extended by the files of a space and then by those of a member. */
Machines make_machines(const std::vector<ProfileFile> &space, const std::vector<ProfileFile> &member = {});

/** The `.json` files in `machines` of a folder; nothing when the folder is not there. */
std::optional<std::vector<ProfileFile>> read_machine_files(const std::string &folder);

/** The machines with those of the two folders, each read on another thread for at most `patience`; empty for no folder. */
Machines load_machines(const std::string &space_folder, const std::string &member_folder, const ReadProfiles &read = &read_machine_files,
                       std::chrono::milliseconds patience = std::chrono::seconds(2));

/** The machine with an ID, or null. */
const Machine *find(const std::vector<Machine> &machines, std::string_view id);

/** A machine as `machine` in the schema: its file with `owner`, `file`, `ready` and `blocking`. */
json::Value to_json(const Machine &machine);

/** Reads what to_json() gave, or a file whose fields the schema has checked. What it says about being ready does not count (C5). */
Machine machine_of(const json::Value &value);

/** Those that whoever asks a view gives in `args.machines`. */
std::vector<Machine> machines_in(const json::Value &args);

/** As `machines` in the schema says. */
json::Value to_json(const Machines &machines);

} // namespace core::cam
