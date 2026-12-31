/**
 * @file
 * Writes the moves of a path one after another, from where the bit is now.
 */
#pragma once

#include "core/cam/path.h"

#include <cmath>
#include <numbers>
#include <vector>

namespace core::cam {

/** How far the bit stops over material that is there still, when it comes down as fast as the machine can, in mm. */
inline constexpr double OVER = 0.5;

class Pen {
  public:
    Pen(std::vector<Move> &moves, double top) : moves_(moves), clear_(top + CLEARANCE) {}

    double z() const { return moves_.back().z; }
    cutting::Point at() const { return moves_.back().to; }

    /** Lifts the bit out and brings it over a point. */
    void over(cutting::Point p) {
        lift();
        moves_.push_back({.motion = Motion::rapid, .to = p, .z = clear_});
    }
    void lift() {
        if (!moves_.empty() && z() < clear_)
            moves_.push_back({.motion = Motion::rapid, .to = at(), .z = clear_});
    }
    /** Goes up or down on the spot. */
    void height(Motion motion, double z) {
        if (std::abs(z - this->z()) > 1e-9)
            moves_.push_back({.motion = motion, .to = at(), .z = z});
    }
    /** Follows a way at the height where the bit is. */
    void along(const Ring &way) {
        for (const auto &piece : way)
            add(Motion::cut, piece, z());
    }
    void to(cutting::Point p) {
        if (apart(p, at()) > 1e-9)
            moves_.push_back({.motion = Motion::cut, .to = p, .z = z()});
    }
    /** Goes straight to a point at another height, cutting on the way. */
    void to(cutting::Point p, double z) {
        if (apart(p, at()) > 1e-9 || std::abs(z - this->z()) > 1e-9)
            moves_.push_back({.motion = z < this->z() - 1e-9 ? Motion::ramp : Motion::cut, .to = p, .z = z});
    }
    /** Follows a way and goes down evenly along it, to a height at its end. */
    void down_along(const Ring &way, double to) {
        const double from = z(), length = length_of(way);
        double done = 0;
        for (const auto &piece : way) {
            done += length_of(piece);
            add(Motion::ramp, piece, from + (to - from) * done / length);
        }
    }

  private:
    void add(Motion motion, const cutting::Piece &piece, double z) {
        const bool arc = piece.form == cutting::Form::arc;
        moves_.push_back({.motion = motion, .to = piece.to, .z = z, .sweep = arc ? piece.sweep : 0, .centre = arc ? piece.centre : cutting::Point{}});
    }

    std::vector<Move> &moves_;
    double clear_;
};

/** How long a way down from one height to another must be to be no steeper than RAMP. */
inline double ramp_length(double down) { return down / std::tan(RAMP * std::numbers::pi / 180) * 1.0001; }

} // namespace core::cam
