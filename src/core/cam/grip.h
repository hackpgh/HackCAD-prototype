/**
 * @file
 * Whether what holds the blank of a setup holds enough of it (R-CAM-022). HackCAD cannot measure how hard a vise clamps, so this is a
 * warning that a member confirms, and never says that the blank is safe.
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/placement.h"
#include "core/cam/remaining.h"
#include "core/cam/simulation.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** The limits of a grip; all three are assumed (R-CAM-022). */
inline constexpr double LEAST_CONTACT = 0.5; ///< Of the area of a jaw.
inline constexpr double LEAST_WALL = 6;      ///< In mm.
inline constexpr double MOST_UNEVEN = 0.5;   ///< In mm.
/** How thick a jaw of the vise counts as when the bit has to keep clear of it, in mm; assumed. */
inline constexpr double JAW_THICK = 50;

/** What is known about the grip of a setup. */
struct Grip {
    enum class State {
        enough, ///< The jaws have enough contact, or clamps are placed: nothing to confirm.
        warned, ///< Something is known to be bad.
        open,   ///< Nobody checked it, for there is nothing to check it with. Never a passed check (C7).
    };
    State state = State::open;
    std::string text;                      ///< In one line.
    std::vector<std::string> reasons = {}; ///< Of a warning, each with its value.
    std::string key;                       ///< Of everything that it depends on.
    bool confirmed = false;                ///< By a member, for exactly this key.
    std::optional<double> contact = {};    ///< Of the jaw with less of it, from 0 to 1.
    std::optional<double> wall = {};       ///< The thinnest that is between the jaws, in mm.
    std::optional<double> uneven = {};     ///< How far the picked face is out of flat, in mm.
    std::vector<Obstacle> obstacles = {};  ///< What the bit has to keep clear of, in the coordinates of the setup.
    std::string unheld = {};               ///< Why its distance to the bit cannot be checked; empty when it can.

    /** Whether the job can be posted as far as the grip goes. */
    bool may_post() const { return state == State::enough || confirmed; }
};

/** Checks the grip of the setup with a place in a job, on the blank that the setups before leave. */
Grip grip_of(const Model &model, const Job &job, std::size_t setup, const Remaining &left, const Stop &stop = &never_stop);

} // namespace core::cam
