/**
 * @file
 * Whether a face is good to sketch on, and what to offer when it is not (R-SKT-007).
 */
#pragma once

#include "core/attach/attachment.h"

#include <optional>
#include <string>
#include <vector>

namespace core::attach {

/** Where a body comes from. */
enum class Made {
    here,     ///< From the features of the project.
    inserted, ///< From a library part, which may well be long and narrow.
};

/** Whether a sketch can simply start on a face. */
enum class Fit {
    suitable,
    narrow,      ///< Narrower than 3 mm, or, on a body made here, than an eighth of its length.
    turned_away, ///< More than 80° away from the viewer.
    curved,      ///< Not flat.
};

/** As the view `sketch_face` has it: `suitable`, `narrow`, `turned away` or `curved`. */
const char *name_of(Fit fit);

/** Sorts a flat face; `viewer` is the direction from the face to who looks at it. A narrow one is narrow first. */
Fit fit_of(const kernel::FlatFace &face, Made made, const kernel::Vec3 &viewer);

/** One plane that a sketch can start on. */
struct Offer {
    std::string kind;             ///< `face`, `plane`, `tangent` or `projected`.
    json::Object attachment;      ///< As attachment.h describes.
    std::optional<FaceName> onto; ///< The curved face that a projected sketch is for.
    kernel::Plane plane;
};

/** What a click on a face leads to. */
struct Offers {
    Fit fit = Fit::suitable;
    /**
     * The best one first. A suitable face: the face alone. One that is not: the Top, Front and Right planes through the
     * point, closest to facing the viewer first, then the face. A curved one: the tangent plane, the projected sketch,
     * then the three planes.
     */
    std::vector<Offer> list;
};

/**
 * Works them out for a click at a point of a face.
 * @param shape the body
 * @param face its number
 * @param name its name
 * @param made where the body comes from
 * @param at the point
 * @param viewer the direction from there to who looks at it
 */
kernel::Result<Offers> offers(const kernel::Shape &shape, std::uint32_t face, const FaceName &name, Made made,
                              const kernel::Vec3 &at, const kernel::Vec3 &viewer);

} // namespace core::attach
