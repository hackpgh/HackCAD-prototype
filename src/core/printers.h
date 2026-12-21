/**
 * @file
 * Printer profiles (A-PROF-1, R-PRT-001, R-PRT-002): a printer's bed, nozzle, filament slots and the gaps that fits use,
 * as data. Two are built in, from `data/printers`. A space adds or changes them with files in `printers` of its shared
 * folder, and a member with files in `printers` of their own folder; an ID that is there again replaces the one before,
 * in that order. Files are only ever read, never run.
 *
 * File: `id`, `name`, `build_volume` {`x`, `y`, `z`} in mm, `nozzle` in mm, `slots` (1 to 16), `clearances` by name
 * (CLEARANCES) in mm, each a number or {`value`, `origin`, `date`}, and optionally `slicer` and `sources`: by field, where
 * its numbers come from.
 */
#pragma once

#include "core/json.h"
#include "core/profiles.h"
#include "core/refusal.h"

#include <array>
#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core {

/** The gaps of every printer, by the name formulas read after `printer.` (R-PRT-002 C1). */
inline constexpr std::array<std::string_view, 5> CLEARANCES{"press", "slip", "run", "hinge", "clear"};

/** The largest gap that a profile takes, in mm (R-PRT-002 C7); the smallest is 0. */
inline constexpr double LARGEST_GAP = 2;

/** One gap and where it came from (R-PRT-002 C8). */
struct Clearance {
    double value = 0;
    std::string origin = "default"; ///< `default`, `edited` or `Test fit`.
    std::string date = {};          ///< Of the edit or the test, as YYYY-MM-DD; empty for a default.

    bool operator==(const Clearance &) const = default;
};

/** Who a profile belongs to; only a member's own can be changed in place. */
enum class PrinterOwner { built_in, space, member };

/** A printer profile. */
struct Printer {
    std::string id;
    std::string name;
    std::string slicer;    ///< `prusaslicer` or `bambustudio`; empty when the file has none.
    double x = 0, y = 0, z = 0; ///< The build volume in mm.
    double nozzle = 0;     ///< The diameter in mm.
    int slots = 0;         ///< Filaments loaded at once.
    std::map<std::string, Clearance, std::less<>> clearances; ///< All of CLEARANCES.
    std::map<std::string, std::string, std::less<>> sources;  ///< By field of the file, such as `build_volume`.
    PrinterOwner owner = PrinterOwner::built_in;
    std::string file = {}; ///< Its name without the folder; empty for a built-in one.
};

/** The printers, and what was wrong with the files. */
struct Printers {
    std::vector<Printer> printers; ///< The built-in ones first, then new ones in the order of their files.
    std::vector<FaultyFile> faulty;
    bool reached = true; ///< False when the space folder is not there or did not answer in time.
};

/** The gap a preset word of the picker stands for (R-PRT-002 C2): Tight, Normal or Loose. */
std::optional<std::string_view> preset(std::string_view word);

/** The `.json` files in `printers` of a folder; nothing when the folder is not there. */
std::optional<std::vector<ProfileFile>> read_printer_files(const std::string &folder);

/** The built-in printers, changed and extended by the files of a space and then by those of the member. */
Printers make_printers(const std::vector<ProfileFile> &space, const std::vector<ProfileFile> &member = {});

/** The built-in printers alone, made once. */
const Printers &builtin_printers();

/**
 * The printers of a space folder and a member's folder, each read on another thread for at most `patience`.
 * @param space_folder, member_folder in UTF-8; empty for none
 */
Printers load_printers(const std::string &space_folder, const std::string &member_folder,
                       const ReadProfiles &read = &read_printer_files, std::chrono::milliseconds patience = std::chrono::seconds(2));

/** The printer with an ID, or null. */
const Printer *find_printer(const Printers &printers, std::string_view id);

/** Why a gap cannot be used, naming the range; nothing when it can. */
std::optional<std::string> gap_problem(double value);

/**
 * The member's own copy of a printer with some gaps changed, each marked `edited` with the date; a gap that stays as it was
 * keeps its mark (R-PRT-002 C6 to C8). Refused when a name is not one of CLEARANCES or a value is out of range.
 */
std::variant<Printer, Refusal> with_clearances(const Printer &printer, const std::map<std::string, double, std::less<>> &changed,
                                               std::string_view date);

/** Writes a member's printer as `printers/<id>.json` into their folder, which is made when it is not there. */
std::optional<Refusal> save_printer(const std::string &member_folder, const Printer &printer);

/** What a project keeps of a printer: `source` in the schema, with the gaps and the nozzle, the bed, and test-fit marks. */
json::Value source_json(const Printer &printer);

/** As `printers` in the schema says. */
json::Value to_json(const Printers &printers);

} // namespace core
