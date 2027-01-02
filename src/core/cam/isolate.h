/**
 * @file
 * Cuts the copper between the nets of a board free (R-CAM-035): the bit goes around all copper of the side that looks up, close to it
 * and then farther out.
 */
#pragma once

#include "core/cam/copper.h"
#include "core/cam/milled_board.h"
#include "core/cam/toolpath.h"

#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** The type of the operation. */
inline constexpr const char *ISOLATE = "isolation";

/** What a new isolation does (R-CAM-035 C4). */
inline constexpr double USUAL_ISOLATION_DEPTH = 0.1;
inline constexpr int USUAL_PASSES = 3;
inline constexpr double USUAL_OVERLAP = 50;
/** The deepest isolation, in mm (C10). */
inline constexpr double DEEPEST_ISOLATION = 0.5;
/** How much deeper than the copper is thick a smaller depth has to stay that is offered, in mm (C9). */
inline constexpr double INTO_BOARD = 0.03;
/** A gap may be this much narrower than the cut and is cut all the same: less than half of it goes off the copper on each side, in mm. */
inline constexpr double GAP_GIVES = 0.005;

/** A length on a board in words: under 0.1 in with four decimals, since the copper, 0.0014 in, and a cut differ only there. */
std::string fine_length(double mm, Units units);

/** The settings of an isolation. */
struct Isolation {
    double depth = USUAL_ISOLATION_DEPTH;
    int passes = USUAL_PASSES;
    double overlap = USUAL_OVERLAP; ///< In percent of the width of a cut.
};
Isolation isolation_in(const json::Object &settings);
// trace: R-CAM-037.C25
/** Why they cannot be used; empty when they can. A cut that follows measured heights may be LEVEL_GIVES too shallow, so it has to go deeper by that. */
std::string isolation_problem(const Isolation &isolation, double copper, bool levelled, Units units);

/** How wide a bit cuts at a depth, or in `problem` why that cannot be told or it cannot cut so deep (C3). */
struct CutWidth {
    double width = 0;
    std::string problem = {};
};
CutWidth isolation_width(const Bit &bit, double depth, Units units);
/** How deep a bit goes to cut as wide as this; nothing for one that is not pointed or is wider at its tip. */
std::optional<double> depth_for_width(const Bit &bit, double width);

/** How wide the strip along the copper gets that all passes clear (C4). */
double cleared(double width, int passes, double overlap);

/** The ways around some copper and the places where the bit does not fit. */
struct Isolating {
    std::vector<Around> passes; ///< The nearest first.
    std::vector<CopperGap> gaps; ///< Between nets, narrower than the cut: none of the ways goes through them (C6, C7).
    std::string problem = {};
};
/** What a job is told about gaps that stay uncut: the first few with their place, and how many more there are (C8). */
std::vector<std::string> gap_blocks(const std::vector<CopperGap> &gaps, double width, Units units);
// trace: R-CAM-035.C4, R-CAM-035.C6
Isolating isolating(const Copper &copper, double width, int passes, double overlap);

/** Cuts it: `isolate`. */
void cut_isolation(const Shop &shop, const Operation &operation, const Workpiece &piece, const Bit &bit, Toolpath &result);

/**
 * Looks whether another operation of a board, a drill or its outline, takes copper away that it has to leave (R-CAM-036 C6), and says so
 * in `warnings` and `blocks`.
 */
void check_board(const Shop &shop, const Operation &operation, const Workpiece &piece, const Bit &bit, Toolpath &result);

} // namespace core::cam
