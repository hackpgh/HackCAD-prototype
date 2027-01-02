/**
 * @file
 * The program with which a machine that has a probe measures the copper in a grid before a shallow cut (R-CAM-037 C2, C4, C5). It starts no
 * spindle and cuts nothing, and counts only after a reader of its own has found nothing else in it.
 */
#pragma once

#include "core/cam/gcode_reader.h"
#include "core/cam/machine.h"
#include "core/cam/post_files.h"
#include "core/cutting/pieces.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::cam {

/** As far below the zero as a probing move goes at the most, in mm (C5). */
inline constexpr double PROBE_DEPTH = 3;
/** How fast it goes down, in mm/min: assumed, slow enough for a probe that a hand holds on a copper board. */
inline constexpr double PROBE_FEED = 50;

/**
 * Why a machine measures by hand and not with a probe, in a sentence: it has none, or its template has no block `probe` that HackCAD can
 * trust; empty when it can probe. Only G38.2 is taken: it stops the program when nothing was touched, and G38.3 goes on as if something
 * was. Sources: https://linuxcnc.org/docs/stable/html/gcode/g-code.html#gcode:g38 and
 * https://github.com/gnea/grbl/wiki/Grbl-v1.1-Interface, alarm 5 (both checked 2027-01-01).
 */
std::string no_probe(const Machine &machine);

/** What a probing file measures. */
struct Probing {
    const Machine &machine;
    std::vector<cutting::Point> points = {}; ///< In the order of their numbers, in the coordinates of the setup.
    double safe = 0;                         ///< The height for going sideways, over everything that stands there, in mm.
    std::string stem = {};                   ///< How the name of the file begins; the name of the setup is in it.
    std::vector<std::string> heading = {};   ///< In plain sentences.
};

// trace: R-CAM-037.C2, R-CAM-037.C4, R-CAM-037.C5
/** The file, read back, or why there is none. */
std::variant<NamedText, std::string> probe_file(const Probing &probing);

/** The first line of a probing file that may not be in it, or that does not measure the points in their order; nothing when there is none. */
std::optional<Fault> read_probe_file(const Probing &probing, std::string_view text);

} // namespace core::cam
