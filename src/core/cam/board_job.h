/**
 * @file
 * The job that mills a board (R-CAM-036): an ordinary job with the operations that the copper, the holes and the outline ask for, on one
 * side or on both, with the bits that suit them.
 */
#pragma once

#include "core/cam/bit.h"
#include "core/cam/copper.h"
#include "core/cam/isolate.h"
#include "core/cam/job.h"
#include "core/cam/milled_board.h"
#include "core/cam/placement.h"
#include "core/cam/turn.h"
#include "core/commands.h"
#include "core/json.h"
#include "core/refusal.h"

#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::cam {

/** The widest bit that cuts the outline of a board, in mm (R-CAM-036 C5). */
inline constexpr double BOARD_OUTLINE = 2;

/** Adds the job for the body `args.body`, a board, to what is there already; `command:add_board_job` in the schema has the arguments. */
std::variant<Applied, Refusal> add_board_job(Applied result, const json::Value &args);

/** Chooses the bits for the operations of a setup that have none; one that nothing suits stays without (R-CAM-036 C4). */
void choose_bits(const Model &model, Job &job, Setup &setup, const std::vector<Bit> &bits, const BoardCopper &source);

/** Two pins for a setup on the line that the board is turned around, with a margin that has room for them. */
std::optional<Refusal> give_pins(const Model &model, Job &job, const Reach &reach, double diameter = USUAL_PIN, std::size_t setup = 1);

/** The pins whose holes go through the board of a job or its copper, or come nearer to them than `room`, by name; none for another part. */
std::vector<std::string> pins_in_board(const Model &model, const Job &job, double room = 0);
/** How far a pin has to keep from a board so that nothing that is cut there gets at it, in mm. */
double pin_room(const Job &job);

/** Remembers the board that a job was made for: its state and how thick it is. */
void remember_board(const Model &model, Job &job);

/** The drill that somebody has whose size is closest to a hole's, in mm; none when there is no drill. */
const Bit *nearest_drill(const std::vector<Bit> &bits, double hole);

/** Another way to cut an isolation that gets into its narrowest gap (R-CAM-035 C9): a bit, or a depth for the one that is there. */
struct FinerCut {
    const Bit *bit = nullptr;
    std::optional<double> depth = {};
    double width = 0; ///< How wide that cuts.
};
/** The widest pointed bit that somebody has and that gets into a gap; else a smaller depth that still goes through the copper; else nothing. */
std::optional<FinerCut> finer_cut(const std::vector<Bit> &bits, const Bit *now, double depth, double gap, double copper, Units units);

} // namespace core::cam
