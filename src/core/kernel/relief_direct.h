/**
 * @file
 * Sets flat shapes into a flat face without a boolean operation, whose time grows with the square of their number: a scale has hundreds
 * of them, a drawing thousands. It includes Open CASCADE: nothing outside this folder may include it.
 */
#pragma once

#include "core/kernel/history.h"

#include <TopoDS_Face.hxx>
#include <TopoDS_Shape.hxx>
#include <gp_Pln.hxx>

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace kernel {

/** A solid that is joined to the body or cut from it, and what its faces come from. */
struct ReliefTool {
    TopoDS_Shape solid;
    std::vector<std::pair<TopoDS_Shape, From>> faces;
    TopoDS_Shape lid; ///< Its face in the plane of a flat face it is made for; empty for other tools.
};

/** The body with the shapes that stand alone, and the numbers from 0 of those that do not. */
struct SetIn {
    std::optional<Made> made; ///< Nothing when none does.
    std::vector<std::size_t> rest;
};

/**
 * Raises or sinks the shapes that stand alone.
 * @param face the flat face, as the body has it
 * @param tools one for each shape, made with a lid in the plane of the face
 */
Result<SetIn> set_into(const TopoDS_Shape &body, const TopoDS_Face &face, const gp_Pln &plane, const std::vector<Profile> &shapes,
                       const std::vector<ReliefTool> &tools, bool raise, double depth);

} // namespace kernel
