/**
 * @file
 * Where a body stands in the view when that is not where its mesh has it: so many copies of one part are drawn from one mesh.
 */
#pragma once

#include "cut.h"
#include "vec.h"

#include <array>
#include <cstddef>
#include <memory>
#include <utility>

namespace render {

/** A turn and then a shift: a point p of the mesh stands at turn * p + shift. The turn is given by rows and changes no lengths. */
struct Placement {
    std::array<double, 9> turn{1, 0, 0, 0, 1, 0, 0, 0, 1};
    Vec3 shift;
    bool operator==(const Placement &) const = default;

    /** From the twelve numbers that the core writes: three rows of the turn, then the shift. */
    static Placement of(const std::array<double, 12> &at) {
        return {{at[0], at[1], at[2], at[3], at[4], at[5], at[6], at[7], at[8]}, {at[9], at[10], at[11]}};
    }
    /** Whether the body stays where its mesh has it. */
    bool stays() const { return *this == Placement{}; }

    /** A direction of the mesh, in space. */
    Vec3 turned(const Vec3 &d) const {
        return {turn[0] * d.x + turn[1] * d.y + turn[2] * d.z, turn[3] * d.x + turn[4] * d.y + turn[5] * d.z,
                turn[6] * d.x + turn[7] * d.y + turn[8] * d.z};
    }
    /** A point of the mesh, in space. */
    Vec3 point(const Vec3 &p) const { return turned(p) + shift; }
    /** A direction in space, as the mesh has it. */
    Vec3 unturned(const Vec3 &d) const {
        return {turn[0] * d.x + turn[3] * d.y + turn[6] * d.z, turn[1] * d.x + turn[4] * d.y + turn[7] * d.z,
                turn[2] * d.x + turn[5] * d.y + turn[8] * d.z};
    }
    /** A point in space, as the mesh has it. */
    Vec3 back(const Vec3 &p) const { return unturned(p - shift); }
    /** What takes it back to where its mesh has it. */
    Placement undone() const { return {{turn[0], turn[3], turn[6], turn[1], turn[4], turn[7], turn[2], turn[5], turn[8]}, unturned(shift) * -1}; }
    /** The place of something that stands at `inner` in what stands here. */
    Placement then_inside(const Placement &inner) const {
        Placement all;
        for (std::size_t row = 0; row < 3; ++row)
            for (std::size_t column = 0; column < 3; ++column)
                all.turn[3 * row + column] = turn[3 * row] * inner.turn[column] + turn[3 * row + 1] * inner.turn[3 + column] +
                                             turn[3 * row + 2] * inner.turn[6 + column];
        all.shift = point(inner.shift);
        return all;
    }
    /** A plane in space, as the mesh has it. */
    Cut back(const Cut &cut) const { return {unturned(cut.normal), cut.distance - dot(cut.normal, shift)}; }
};

/** A body and where it stands. Any number of them share one body, which is then in memory once, here and on the graphics device. */
struct Placed {
    std::shared_ptr<const Body> body;
    Placement at;
    bool operator==(const Placed &) const = default;

    const Body *operator->() const { return body.get(); }
    const Body &operator*() const { return *body; }
};

} // namespace render
