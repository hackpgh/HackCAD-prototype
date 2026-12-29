/**
 * @file
 * What a joint finds on a shape (R-ASM-004 C8, C9): whether a picked face, edge or corner is a line, a flat face or a point, its frame,
 * which types of joint it suits, and where it is after the shape has changed.
 */
#pragma once

#include "core/assembly/mate.h"
#include "core/attach/body.h"
#include "core/kernel/anatomy.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace assembly {

/** What a pick turned out to be. */
struct Found {
    Sort sort = Sort::whole;
    At frame = HERE;      ///< In the axes of the part.
    bool centred = false; ///< A round edge: its frame lies at its centre, so it is good for a point too.
    std::string words;    ///< Such as `top face` or `round edge`.
};

/** `face`, `edge` or `corner` as the kernel has them. */
std::optional<kernel::Part> part_named(std::string_view on);

/** What a face, an edge or a corner is; nothing for a form that gives neither a line, a flat face nor a point, such as a cone. */
std::optional<Found> found_on(const core::attach::Body &body, kernel::Part kind, std::uint32_t number);

/** A frame with its z along one way and its x as near as it can be to another. */
At frame_of(const kernel::Vec3 &origin, const kernel::Vec3 &z, kernel::Vec3 x);

/** What a type of joint takes from a pick; nothing when the pick does not suit it. */
std::optional<Found> suited(solver::Type type, Found found);
/** What people have to pick for a type: `a straight edge, a flat face or something round`. */
std::string needs(solver::Type type);

/** Reads the frame of an end again on the shape as it is now; what is not found keeps the last frame, and its state says so. */
void read_again(const core::Model &model, const core::attach::Bodies &bodies, const std::string &source, End &end);

/** The joints of a model with all their picks read again; those of which nothing changed are the same objects. */
std::vector<std::shared_ptr<const Mate>> read_all_again(const core::Model &model);

} // namespace assembly
