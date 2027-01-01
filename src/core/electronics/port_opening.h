/**
 * @file
 * An opening for a port in a wall (R-ELEC-027), whether the wall is that of an enclosure or of a shell that a member drew.
 */
#pragma once

#include "core/electronics/carrier.h"
#include "core/features/joint.h"
#include "core/json.h"
#include "core/kernel/motion.h"

#include <string>

namespace core::electronics {

inline constexpr double PORT_REACH = 3; ///< How far from the wall a port may end and still get an opening (R-ELEC-027 C1).
inline constexpr double PORT_ROOM = 1;  ///< Around a port on every side.
inline constexpr double NOTCH = 6;      ///< The radius of a finger notch (R-ELEC-027 C6).

/** What a port gets. */
struct CasePort {
    enum class State { opening, away, unknown, none } state = State::none; ///< `unknown`: nobody knows its height; `none`: it faces no wall.
    Facing facing;
    bool on = false, notch = false;
};

/** What a port gets whose way out meets a wall after a gap. */
CasePort::State state_of(const CarrierPort &port, double gap);

/** What is cut for a port, from one distance before it to another, `width` × `height` around its middle. */
features::joint::Piece port_piece(const CarrierPort &port, double from, double to, double width, double height);
/** As wide and high as the port with its room. */
features::joint::Piece port_piece(const CarrierPort &port, double from, double to);
/** The half disc for a finger, away from the board: for notch_of(). */
features::joint::Piece notch_piece(const CarrierPort &port, double from, double to);

/** A half disc of a notch as a solid with the names of its faces; it is as wide as `wide`, on the side to which `v` points. */
kernel::Result<features::Named> notch_of(const features::joint::Piece &piece, const std::string &step);

/** `case_port` in the schema; `out` is how far the outside of the wall is from the port. */
json::Value port_json(const CarrierPort &port, const CasePort &made, const kernel::Motion &at, double out);

} // namespace core::electronics
