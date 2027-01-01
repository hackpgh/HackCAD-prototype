/**
 * @file
 * A case around a board (R-ELEC-026, R-ELEC-027). It is the feature `board_enclosure` in the part of its base, and the step
 * `board_enclosure_lid` with `of` in the part of its lid. The settings name the `board` by its step and give `wall`, `clearance`,
 * `standoff` (its height), `fixing` (`insert` or `screw`), `size` of the screws, `lid` (`snap` or `screws`), `fan` (0, 30 or 40), `off`
 * and `notches` (IDs of ports), and `vents`. All the rest follows from the board each time it is built.
 */
#pragma once

#include "core/electronics/carrier.h"
#include "core/electronics/port_opening.h"
#include "core/electronics/standoffs.h"
#include "core/features/joint.h"
#include "core/json.h"
#include "core/model.h"
#include "core/refusal.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::electronics {

/** The types of its steps. */
inline constexpr const char *BOARD_ENCLOSURE = "board_enclosure", *BOARD_ENCLOSURE_LID = "board_enclosure_lid";

/** What a case is unless people choose, in mm; the gap, the room and the standoff are assumed. */
inline constexpr double CASE_WALL = 2, CASE_CLEARANCE = 1;
inline constexpr double CASE_ROOM = 2;       ///< Above the tallest part (R-ELEC-026 C4).
inline constexpr double VENT = 2;            ///< The width of a slot and the bar beside it (R-ELEC-027 C7).

/** What the members of the project chose. */
struct CaseSettings {
    std::string board;
    double wall = CASE_WALL, standoff = STANDOFF;
    std::optional<double> clearance; ///< Nothing: 1 mm around a board and 0 around a plate.
    std::string size;                ///< Of the screws; empty for the largest that goes through each hole.
    bool inserts = true, snap = true, vents = true;
    int fan = 0;
    std::vector<std::string> off, notches;
};
CaseSettings case_settings(const json::Object &params);

/** What is added to a box and then cut from it. */
struct CasePieces {
    std::vector<features::joint::Piece> add, cut;
    std::vector<features::joint::Piece> notches; ///< Cut too: half discs for notch_of().
};

/** A case, worked out. */
struct Enclosure {
    std::string feature, name;
    Carrier carrier;
    CaseSettings settings;
    double clearance = CASE_CLEARANCE;
    double standoff = STANDOFF;      ///< As high as the parts below the board need it.
    double slip = 0.2;               ///< The gap between the lid and the base, from the printer.
    double least_wall = 0.8;         ///< That the printer can make.
    std::vector<CasePort> ports;     ///< One for each port of the board.
    std::vector<std::string> screws; ///< Of the standoffs, each size once.
    std::size_t vent_slots = 0;
    CasePieces base, lid;

    double floor() const { return -standoff; }
    /** Where the lid begins, which is the height of the walls. */
    double top() const { return carrier.above + CASE_ROOM; }
    bool corners() const { return carrier.holes.empty(); }
    bool warm() const;
};

/** How the refusal of a wall begins that the printer cannot make. */
inline const std::string WALL_TOO_THIN = "Your printer needs at least ";

/** The case as its settings say; refused with the reason when it cannot be. */
std::variant<Enclosure, Refusal> enclosure_of(const Model &model, const Feature &feature);

/** How deep the lip of a lid that snaps on reaches into the base, and how thick it is, in mm. */
inline constexpr double LIP_DEEP = 1.8, LIP_THICK = 1.2;

/** The outline of a board made larger by a distance, its pieces named after those of the board; `before` goes in front of each. */
kernel::Result<Rim> grown_rim(const Rim &rim, double distance, const std::string &before = {});

} // namespace core::electronics
