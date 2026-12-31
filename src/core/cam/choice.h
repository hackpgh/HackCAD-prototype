/**
 * @file
 * Which bit suits a cut (R-CAM-006), and what another one changes when the right one is missing (R-CAM-008). A bit that would take
 * away material outside the wanted shape, or whose holder would touch the part, is never named.
 */
#pragma once

#include "core/cam/bit.h"
#include "core/json.h"
#include "core/units.h"

#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** What a cut asks of its bit. Lengths in mm; one that is missing is not known and asks nothing. */
struct Need {
    std::string type;                    ///< `operation_type` in the schema.
    std::optional<double> narrowest = {}; ///< The width of the narrowest place that the bit must get into.
    std::optional<double> corner = {};    ///< The radius of the tightest inside corner.
    std::optional<double> depth = {};     ///< How deep it cuts.
    std::optional<double> line = {};      ///< The width of engraved lines.
    std::optional<double> hole = {};      ///< The diameter of a drilled or tapped hole, or of the hole under a countersink.
    std::optional<double> head = {};      ///< The diameter of the screw head of a countersink.
    std::optional<double> angle = {};     ///< Of a countersink or a V-carve, in degrees.
    std::string material = {};            ///< One of MATERIALS; empty when it is not known.
    bool sheet = false;                   ///< Whether it is cut from sheet goods.
    double accepted = 0;                  ///< The difference between a hole and its drill that somebody accepted.
};

/** How far a drill may be from the hole that is drawn without anybody being asked (R-CAM-013 C7). */
inline constexpr double DRILL_DIFFERENCE = 0.05;

/** The need of an operation: its `need` (`cam_need` in the schema) and the depth in its settings. */
Need need_of(const std::string &type, const json::Object &need, const json::Object &settings, std::string material, bool sheet);

/** Whether the cut makes a hole as wide as its bit. */
bool is_drilling(const Need &need);

/** Why a bit does not suit a cut; nothing when it does (R-CAM-006 C1). */
std::optional<std::string> unsuited(const Bit &bit, const Need &need, Units units);

/** Why a bit would spoil the part: it is too short, or takes away material that must stay (R-CAM-008 C3); nothing when it would not. */
std::optional<std::string> harm_of(const Bit &bit, const Need &need, Units units);

/** How much wider than a hole its drill is, to a ten-thousandth of a mm; below 0 when it is narrower. */
double difference_of(const Bit &drill, double hole);
/** The same as one sentence with both widths (R-CAM-013 C8). */
std::string difference_text(const Bit &drill, double hole, Units units);

/** A bit that is named to the member, and why. */
struct Choice {
    const Bit *bit = nullptr;
    std::string reason; ///< One sentence with the limit that decided (R-CAM-006 C5).
};

/**
 * The best bit of a list, or none (R-CAM-006 C2 to C4, C7).
 * @param used the IDs of the bits that the job has already
 * @param owned whether only bits count that the space or the member has, or only the others
 */
std::optional<Choice> best_bit(const std::vector<Bit> &bits, const Need &need, const std::vector<std::string> &used, bool owned, Units units);

/** What the space lacks when no bit suits: "No flat bit at most 1/4 in wide that reaches at least 30 mm in the space library." (R-CAM-006 C6). */
std::string needed_text(const Need &need, Units units);

/** Another bit and what it changes. */
struct Substitute {
    const Bit *bit = nullptr;
    double effect = 0; ///< How far the result is from the wanted one, in mm.
    std::string text;  ///< One sentence with the number (R-CAM-008 C5).
};

/** The owned bits that can stand in, the one with the smallest effect first: the safe choice (R-CAM-008 C3, C4). */
std::vector<Substitute> substitutes(const std::vector<Bit> &bits, const Need &need, Units units);

} // namespace core::cam
