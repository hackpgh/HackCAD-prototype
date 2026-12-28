#include "core/artwork/text.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::artwork {

std::optional<Align> align_from(std::string_view word) {
    for (const auto align : {Align::left, Align::centre, Align::right})
        if (word == word_of(align))
            return align;
    return std::nullopt;
}

const char *word_of(Align align) { return align == Align::left ? "left" : align == Align::centre ? "centre" : "right"; }

std::vector<char32_t> characters_of(std::string_view words) {
    std::vector<char32_t> characters;
    for (std::size_t i = 0; i < words.size();) {
        const auto byte = static_cast<unsigned char>(words[i]);
        const std::size_t length = byte < 0x80 ? 1 : byte >= 0xF0 ? 4 : byte >= 0xE0 ? 3 : 2;
        char32_t character = length == 1 ? byte : byte & (0xFF >> (length + 1));
        if ((byte & 0xC0) == 0x80 || i + length > words.size()) {
            ++i;
            continue;
        }
        for (std::size_t more = 1; more < length; ++more)
            character = character << 6 | (static_cast<unsigned char>(words[i + more]) & 0x3F);
        i += length;
        characters.push_back(character < U' ' ? U' ' : character);
    }
    return characters;
}

std::string utf8(char32_t character) {
    const auto code = static_cast<std::uint32_t>(character);
    const auto more = [&](int shift) { return static_cast<char>(0x80 | (code >> shift & 0x3F)); };
    if (code < 0x80)
        return {static_cast<char>(code)};
    if (code < 0x800)
        return {static_cast<char>(0xC0 | code >> 6), more(0)};
    if (code < 0x10000)
        return {static_cast<char>(0xE0 | code >> 12), more(6), more(0)};
    return {static_cast<char>(0xF0 | code >> 18), more(12), more(6), more(0)};
}

Lettering lettering(std::string_view words, const Letters *letters, Align align) {
    Lettering line;
    double pen = 0;
    for (const auto character : characters_of(words)) {
        const auto own = letters ? letters->find(character) : Letters::const_iterator{};
        const bool found = letters && own != letters->end();
        if (letters ? !found : !built_in_font().has(character))
            if (auto name = utf8(character); std::ranges::find(line.missing, name) == line.missing.end())
                line.missing.push_back(std::move(name));
        const auto glyph = found ? own->second : built_in_font().glyph(character);
        // Letter by letter: where two overlap, neither makes a hole in the other (R-FEAT-028 C3).
        for (auto &shape : moved(grouped(glyph.outlines, Inside::any_direction), {1, 0, 0, 1, pen, 0}))
            line.shapes.push_back(std::move(shape));
        pen += glyph.advance;
    }
    if (const auto box = box_of(line.shapes); !box.empty()) {
        const double at = align == Align::left ? box.low.x : align == Align::centre ? box.middle().x : box.high.x;
        line.shapes = moved(line.shapes, {1, 0, 0, 1, -at, 0});
    }
    return line;
}

} // namespace core::artwork
