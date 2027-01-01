/**
 * @file
 * Library parts as data (A-LIB-1, M-LIB-1, R-LIB-001): one JSON file per part, read, checked and never run.
 *
 * A file has `format` 1, `id`, `version`, `name`, `shelf` (an ID of the catalogue, such as `hardware`), `exposed` (the names
 * of its open settings), `parameters` and `part` as document.json has them, `sizes` (rows with a `name` and `values`: formulas
 * by setting), `connectors` (`name`, `kind` axis or seat, `at` and `direction` in the part's frame), `footprint` (what it cuts
 * into its host) and `metadata` (`source`, `standard`, `tags`, `bom`, `supplier`, `owner`, `licence`, `bought`, `mode`, `date`). A
 * published template (R-LIB-009) also has `settings`: by the name of a setting, its `label` and the `smallest` and `largest`
 * formulas that an inserted copy may give it; `exposed` then names exactly the open settings, none when it is empty. `counts`
 * works out whole numbers from lengths, such as the holes of a rail: setting name, then `along` and `every`, formulas. A machine
 * (R-LIB-012) also has `machine`: its `travel`, the space in which it moves, `from` and `to` three numbers in mm each, and its
 * `feet`, each `at` two numbers with a `size` along x and y. The part's frame: the seat on z = 0, the axis along z, what goes into
 * the host below it. `top` with the text `below` says that people see the top of the part from below, as of a motor whose shaft goes
 * down into its host (R-LIB-018 C1); without it, from above. `mount` (R-ASM-007) is what holds the part and grows out of its host: a
 * `name`, such as `Motor mount`, and the pieces that it adds (`add`) and takes from those again (`cut`), each as one of `footprint`.
 * `electronic` is what a circuit board needs of a part: see electronic.h. `spring` is the weight that a part with a spring moves: see spring.h.
 */
#pragma once

#include "core/json.h"
#include "core/library/electronic.h"
#include "core/library/spring.h"
#include "core/profiles.h"
#include "core/refusal.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace library {

/** The format of the files that this HackCAD reads. */
inline constexpr int FORMAT = 1;

/** The largest file that is read (R-LIB-001 C4). */
inline constexpr std::uintmax_t LARGEST_FILE = std::uintmax_t{20} * 1024 * 1024;
/** The most steps that a part may have (C4). */
inline constexpr std::size_t MOST_STEPS = 2000;
/** The most size rows that a part may have (C4). */
inline constexpr std::size_t MOST_SIZES = 10000;

/** What a part says when nobody wrote where its dimensions come from (R-LIB-001 C5, UXR-LIB-001 C3). */
inline constexpr std::string_view NO_SOURCE = "Source not stated";

/** One named size, such as `M3 × 8`: formulas for some of the settings. */
struct Size {
    std::string name;
    std::map<std::string, std::string, std::less<>> values;
};

/** A named frame for snapping (M-LIB-1 F7). */
struct Connector {
    std::string name;
    std::string kind; ///< `axis` or `seat`.
    std::array<double, 3> at{}, direction{0, 0, 1};
    /** Where it is, as formulas of the part's settings, for one that moves with a length; `at` is then 0 there (see place_of). */
    std::array<std::string, 3> formulas{};
};

/** A setting that counts what fits: as many as go `every` so far on a length `along`, both ends taken, and at least one. */
struct Count {
    std::string along, every; ///< Formulas of the part's settings.
};

/**
 * A solid of a footprint, in the part's frame (M-LIB-1 F8): a cylinder of `diameter`, or a cone from `diameter` at `top` to
 * `diameter2` at the bottom, or a straight `slot` `diameter` wide and `length` long along y; `depth` down from `top`, its axis at
 * (`x`, `y`). Each a formula of the part's settings. With a `fit` (clearance, running, slip or press), the host's printer or
 * machine widens or narrows it by its gap for that fit (R-LIB-006 C4). With a `count`, it is cut that many times, each
 * (`step_x`, `step_y`) after the last.
 */
struct Cut {
    std::string shape; ///< `cylinder`, `cone` or `slot`.
    std::string diameter, diameter2, top, depth;
    std::string x = "0 mm", y = "0 mm", length = {};
    std::string corner = {}; ///< Of a slot: the radius of its corners; empty for sharp ones.
    std::string fit = {}; ///< Empty: cut as drawn.
    std::string count = {}, step_x = "0 mm", step_y = "0 mm"; ///< No count: once.
};

/** What a template says of one of its settings (R-LIB-009 C1): a label for people, and limits for an inserted copy (C3). */
struct SettingInfo {
    std::string label;             ///< Empty: people see its name.
    std::string smallest, largest; ///< Formulas without names; empty for no limit.
};

/** A foot of a machine, as it stands on the ground: a rectangle about its middle, in mm. */
struct Foot {
    double x = 0, y = 0, width = 0, length = 0; ///< The width along x, the length along y.
};

/** What makes a part a machine (R-LIB-012 C2), in the part's frame and in mm. */
struct Machine {
    std::array<double, 3> from{}, to{}; ///< The travel box: the smallest and the largest position along each axis.
    std::vector<Foot> feet;
};

/** What holds a part and is made with its host (R-ASM-007): pieces that stand on the face, less those cut from them again. */
struct Mount {
    std::string name;
    std::vector<Cut> add, cut;
    std::string foot = {}; ///< The height in the part's frame that stands on the face, as a formula such as `0 mm - standoff`; empty: that of its seat.
};

/** Where a part comes from (M-LIB-1 F4). */
enum class Origin { builtin, space, user, project }; ///< `project`: the copy that a project keeps (R-LIB-001 C6).

/** A library part, as its file says. */
struct Part {
    std::string id, version, name;
    std::string shelf;
    Origin origin = Origin::builtin;
    std::vector<std::string> exposed;
    std::vector<Size> sizes;
    std::vector<Connector> connectors;
    std::vector<Cut> footprint;
    std::optional<Mount> mount;       ///< For a part that can be inserted as Part + mount.
    std::string source, standard, bom, supplier, owner, licence;
    std::string screw;                ///< Of a router base: the screw that holds the router, such as `#8-32` (R-LIB-016 C1).
    std::vector<std::string> tags;
    bool bought = false;              ///< A part one buys: its details remind people to check the maker's datasheet.
    std::string process;              ///< How it is made: `cut` for a part that is sawn to length, `print`; empty: `bought`, or as the project makes its bodies.
    std::string mode;                 ///< How it is inserted unless people choose: `reference`, `part`, `footprint`, `mount`; empty for none.
    std::string date;                 ///< When its owner published this version, YYYY-MM-DD (R-LIB-009 C5); empty for none.
    /** Of a template (R-LIB-009): labels and limits by setting. When there are any, `exposed` names exactly the open settings. */
    std::map<std::string, SettingInfo, std::less<>> settings;
    std::map<std::string, Count, std::less<>> counts; ///< The settings that are worked out as whole numbers, by name.
    bool seen_from_below = false;     ///< Its top is the side that points into the host, such as the shaft side of a motor (R-LIB-018 C1).
    std::optional<Machine> machine;   ///< Of a machine, which is only ever a reference (R-LIB-012 C1).
    std::optional<Electronic> electronic; ///< Of an electronic part: its pins and its place on a circuit board (R-ELEC-008 C4).
    std::optional<Spring> spring;     ///< Of a part with a spring: the weight that it moves (R-MOT-015).
    json::Value parameters, features; ///< As in document.json: a list of settings, and the part with its steps.
    std::string file;                 ///< Its name without the folder; empty for the copy of a project.
    std::string text;                 ///< The file as it was read: what a project keeps (R-LIB-001 C6).
};

/** Where a part's dimensions come from, or NO_SOURCE (R-LIB-001 C5). */
std::string source_of(const Part &part);

/** The settings and steps of a part as a document.json of a project has them, with `lastNumbers` that fit their IDs. */
json::Value document_of(const Part &part);

/** Reads one part; refused with the fault named (R-LIB-001 C2 to C4). Nothing in it is run, loaded or followed (C3). */
std::variant<Part, core::Refusal> read_part(std::string_view text, Origin origin = Origin::builtin);

/** The parts of a library, and the files that were refused. */
struct Library {
    std::vector<Part> parts;
    std::vector<core::FaultyFile> faulty;
};

/** Adds the parts of files to a library; a file whose ID is already in it is refused (C2). */
void add_files(Library &library, const std::vector<core::ProfileFile> &files, Origin origin);

/** The built-in library, made once from the files that are part of the program (R-LIB-002 C7, A-LIB-1 K3). */
const Library &builtin_library();

/**
 * The `.json` files in `library` of a folder, without hidden ones, in the order of their names, then those of each installed
 * package in a folder of `library` (R-APP-019), named "<package>/<file>"; one of more than LARGEST_FILE is refused before it
 * is read (C4). Nothing when the folder is not there.
 */
std::optional<std::vector<core::ProfileFile>> read_library_files(const std::string &folder);

/**
 * The built-in library, then the parts in `library` of the space's shared folder, then those of the member's own folder.
 * @param space_folder in UTF-8; empty when there is none, as `member_folder`
 */
Library load_library(const std::string &space_folder, const std::string &member_folder);

/** The part with an ID, or null. */
const Part *find_part(const Library &library, std::string_view id);

/** The connector with a name; the first seat, or the first, when none is named; null when the part has none. */
const Connector *connector_of(const Part &part, std::string_view name = {});

/** The size with a name, or null. */
const Size *find_size(const Part &part, std::string_view name);

} // namespace library
