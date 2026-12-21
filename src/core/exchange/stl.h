/**
 * @file
 * Triangles as an STL file (R-XCH-001): a pure function from them to bytes.
 */
#pragma once

#include "core/exchange/facets.h"

#include <cstddef>
#include <string>
#include <vector>

namespace core::exchange {

/** How an STL file is written. */
struct StlOptions {
    bool ascii = false;  ///< As text; binary otherwise (C2).
    bool inches = false; ///< Its numbers in inches; in millimetres otherwise (C5). The file itself does not say which.
};

/** How many bytes write_stl() gives for so many triangles in binary. */
std::size_t binary_stl_size(std::size_t triangles);

/** The bytes of a file with these bodies, one after the other: the same for the same input, on every computer (C1). */
std::string write_stl(const std::vector<const Facets *> &bodies, const StlOptions &options);

} // namespace core::exchange
