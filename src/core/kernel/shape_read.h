/**
 * @file
 * Reads the text of a shape that a project keeps (R-FEAT-019 C5, R-XCH-006 C4), and trusts nothing in it: a project
 * comes from another member, a broken disk or somebody who means harm. For the kernel adapter only.
 */
#pragma once

#include <TopoDS_Shape.hxx>

#include <string>

namespace kernel {

/**
 * The shape of a text from shape_text(); a null shape for any other text. The kernel's own reader follows every number of
 * a text without a look, also to where nothing is, and ends the program (#306).
 *
 * What comes back is complete and fits together (see need_sound()): every face has a surface, every edge a curve that ends
 * at its corners and lies on its faces, and every number is one the kernel can count with. Whether it is a valid solid is
 * for checked() to say.
 */
TopoDS_Shape shape_of(const std::string &text);

} // namespace kernel
