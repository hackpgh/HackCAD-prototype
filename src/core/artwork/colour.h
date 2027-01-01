/**
 * @file
 * Colours of SVG files by their value, so that one colour is the same in every spelling (R-FEAT-027).
 */
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace core::artwork {

struct Colour {
    unsigned rgb = 0; ///< 0xrrggbb.
    double alpha = 1; ///< From 0, not to be seen, to 1.
};

/** A name, `#rgb`, `rgb()` or `hsl()` in any of their spellings; nothing for what is none of these. */
std::optional<Colour> colour_of(std::string_view text);

/** `#rrggbb`. */
std::string text_of(const Colour &colour);

/** A number from 0 to 1, or a percentage; 1 for anything else. */
double alpha_of(std::string_view text);

} // namespace core::artwork
