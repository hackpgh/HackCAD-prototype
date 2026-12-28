/**
 * @file
 * A line of text as closed outlines (R-SKT-042 C1, C2, C4, C8, R-FEAT-028 C3, C4).
 */
#pragma once

#include "core/artwork/font.h"
#include "core/artwork/outlines.h"

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::artwork {

/** The most characters of one text. */
inline constexpr std::size_t MOST_LETTERS = 200;

/** Which part of the line lies on its anchor. */
enum class Align { left, centre, right };
/** `left`, `centre` and `right`; nothing for another word. */
std::optional<Align> align_from(std::string_view word);
const char *word_of(Align align);

/** A font of this computer, as far as a text needs it; empty for the built-in font. A character that is missing here is not in the font. */
using Letters = std::map<char32_t, Glyph>;

/** A text as outlines, in units of the height of a capital letter: 0,0 is the anchor, on the line that letters stand on. */
struct Lettering {
    Shapes shapes;
    std::vector<std::string> missing; ///< The characters that are drawn in the built-in font instead, each once (C8).
};

/** The characters of a text; what is not UTF-8 is left out, and tabs and line ends are spaces. */
std::vector<char32_t> characters_of(std::string_view words);
std::string utf8(char32_t character);

/**
 * Lays out a line, letter beside letter. Its ink, not the empty room beside it, starts, ends or is centred at the anchor.
 * @param letters nothing for the built-in font
 */
Lettering lettering(std::string_view words, const Letters *letters, Align align);

} // namespace core::artwork
