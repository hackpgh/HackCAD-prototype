/**
 * @file
 * Whether the parts of a shape that was read fit together. For the kernel adapter only.
 */
#pragma once

#include <TopoDS_Shape.hxx>

namespace kernel {

/**
 * Throws Damaged where the parts of a shape do not fit: an edge that runs round a circle a million times, whose curve in
 * space is not where its curve on the face is, or whose ends are not at its corners. Each part is right by itself in such
 * a shape, but the kernel looks at one without end or outside its memory. It is quick, and does not say that a body is
 * a proper solid: checked() does.
 */
void need_sound(const TopoDS_Shape &shape);

} // namespace kernel
