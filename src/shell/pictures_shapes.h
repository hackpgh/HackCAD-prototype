/**
 * @file
 * The shapes that the pictures of pictures.h are made of, in a table for each area: pictures_kinds.cpp, pictures_tools.cpp and
 * pictures_stock.cpp. A new picture goes to the file of its area; all rows with its name stay together in that one file.
 */
#pragma once

#include <QRgb>

#include <span>

namespace pictures {

/** The outline of most shapes, and the fill of one that has none. */
inline constexpr QRgb LINE = 0x6b7278, NONE = 0xffffffff;

/** A part of a picture. A picture is all rows with its name, the first one at the back. */
struct Shape {
    const char *picture;
    const char *path; ///< As in SVG, with two letters more: `O` x y radius is a circle, `R` x y width height radius a box.
    QRgb fill, line;
};

/** The types and the kinds to choose from, such as of a hole or a joint. */
std::span<const Shape> kindShapes();
/** The tools. */
std::span<const Shape> toolShapes();
/** Stock and boards. */
std::span<const Shape> stockShapes();

} // namespace pictures
