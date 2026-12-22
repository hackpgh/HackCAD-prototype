/**
 * @file
 * The text of cutting files: DXF (R-XCH-010) and SVG (R-XCH-011), written here without a library. Lengths in mm, true size.
 */
#pragma once

#include "core/cutting/layout.h"
#include "core/cutting/profile.h"

#include <string>

namespace core::cutting {

/** Which DXF (R-XCH-010 C1). */
enum class DxfVersion {
    r2000, ///< AutoCAD 2000, AC1015: what most programs read.
    r12,   ///< AutoCAD R12, AC1009: for old machines.
};

/**
 * An ASCII DXF file: a layer for each operation with the name and colour of the profile; lines, arcs and circles as they are; ellipses
 * and other curves as ELLIPSE and SPLINE, or as polylines within 0.01 mm when `polylines` is set and always in R12.
 */
std::string dxf_text(const Laid &laid, const CutProfile &profile, DxfVersion version, bool polylines);

/**
 * An SVG 1.1 file of the size of the part in mm, one unit of its view box being 1 mm (R-XCH-011): a group for each operation with
 * the name of its layer as ID; cut and scored lines with the profile's colour and width and no fill, engraved areas filled.
 */
std::string svg_text(const Laid &laid, const CutProfile &profile);

} // namespace core::cutting
