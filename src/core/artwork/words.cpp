#include "core/artwork/words.h"

#include "core/artwork/drawing.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::artwork {
namespace {

/** The letters that a command brings; nothing when one of them cannot be used. */
std::optional<Letters> letters_from(const json::Value &given) {
    const auto *list = given.as<json::Array>();
    if (!list || list->size() > MOST_LETTERS)
        return std::nullopt;
    Letters letters;
    std::size_t curves = 0;
    for (const auto &one : *list) {
        const auto *character = one.member("char") ? one.member("char")->as<std::string>() : nullptr;
        const auto *advance = one.member("advance") ? one.member("advance")->as<double>() : nullptr;
        const auto *outlines = one.member("outlines") ? one.member("outlines")->as<json::Array>() : nullptr;
        if (!character || !advance || !outlines || !(*advance >= 0 && *advance <= 100))
            return std::nullopt;
        const auto characters = characters_of(*character);
        if (characters.size() != 1)
            return std::nullopt;
        Glyph glyph{{}, *advance};
        for (const auto &outline : *outlines) {
            auto read = outline_from(outline);
            if (!read || (curves += read->size()) > MOST_CURVES)
                return std::nullopt;
            glyph.outlines.push_back(std::move(*read));
        }
        letters.insert_or_assign(characters.front(), std::move(glyph));
    }
    return letters;
}

} // namespace

std::variant<Worded, Refusal> worded(const json::Value &args, const std::string &font, Align align) {
    const auto *words = args.member("words") ? args.member("words")->as<std::string>() : nullptr;
    const auto characters = characters_of(words ? *words : "");
    if (std::ranges::all_of(characters, [](char32_t c) { return c == U' '; }))
        return Refusal{"Type the text first."};
    if (characters.size() > MOST_LETTERS)
        return Refusal{"A text has at most " + std::to_string(MOST_LETTERS) + " characters."};
    std::optional<Letters> letters;
    if (font != BUILT_IN_FONT) {
        const auto *given = args.member("letters");
        if (!given)
            return Refusal{"This computer doesn't have " + font + ". Pick another font to change the words."};
        letters = letters_from(*given);
        if (!letters)
            return Refusal{"`letters` has a letter that cannot be used."};
    }
    auto made = lettering(*words, letters ? &*letters : nullptr, align);
    if (made.shapes.empty())
        return Refusal{"This text has nothing to draw."};
    return Worded{*words, font, std::move(made.shapes), std::move(made.missing)};
}

json::Value texts_json(const std::vector<std::string> &all) {
    json::Array list;
    for (const auto &one : all)
        list.push_back({one});
    return {std::move(list)};
}

} // namespace core::artwork
