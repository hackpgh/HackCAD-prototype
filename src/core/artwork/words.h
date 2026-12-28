/**
 * @file
 * The words of a text as commands have them, with the letters of a font of this computer (R-SKT-042 C4, C8, C9, R-FEAT-028 C4).
 */
#pragma once

#include "core/artwork/text.h"
#include "core/json.h"
#include "core/refusal.h"

#include <string>
#include <variant>
#include <vector>

namespace core::artwork {

/** A text that can be kept: its outlines, and the characters its font does not have. */
struct Worded {
    std::string words, font;
    Shapes shapes; ///< In units of the height of a capital letter.
    std::vector<std::string> missing;
};

/**
 * Lays out `words` of a command in `font`, or in the built-in one when it has none. A font of this computer comes with its `letters`
 * (`letters` in hc_schema.json); without them the words cannot change, for the font is not here.
 */
std::variant<Worded, Refusal> worded(const json::Value &args, const std::string &font, Align align);

/** A list of texts in JSON. */
json::Value texts_json(const std::vector<std::string> &all);

} // namespace core::artwork
