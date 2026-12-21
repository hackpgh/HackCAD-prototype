/**
 * @file
 * Reads the history off the kernel's operations. It includes Open CASCADE: nothing outside this folder may include it.
 */
#pragma once

#include "core/kernel/history.h"
#include "core/kernel/inside.h"

#include <BRepBuilderAPI_MakeShape.hxx>

#include <cstdint>
#include <utility>
#include <vector>

namespace kernel {

/** Collects for each face of a result what it comes from. */
class Trace {
  public:
    explicit Trace(const TopoDS_Shape &result);

    /** Says that a shape, if it is a face of the result, comes from something. */
    void add(const TopoDS_Shape &face, From from);

    /** Follows the faces of an operand: those it kept, trimmed, divided or merged. */
    void follow(BRepBuilderAPI_MakeShape &work, const TopoDS_Shape &operand, std::uint32_t number);

    /** Finds the faces that were made along the edges and at the corners of an operand. */
    void generated(BRepBuilderAPI_MakeShape &work, const TopoDS_Shape &operand, std::uint32_t number);

    /** What was found, sorted. */
    std::vector<std::vector<From>> faces() &&;

  private:
    NCollection_IndexedMap<TopoDS_Shape, TopTools_ShapeMapHasher> result_;
    std::vector<std::vector<From>> faces_;
};

/** What the faces of a cut come from, in terms of what its operands came from. */
Made through_cut(const Made &cut, const Made &first, const Made &second);

} // namespace kernel
