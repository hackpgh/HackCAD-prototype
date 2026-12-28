/**
 * @file
 * The built-in font: the outlines of its characters, read by HackCAD itself, so that they are the same on every computer
 * (R-SKT-042 C1, C2, C9).
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::artwork {

/** A character: its outlines from the start of the line of writing, and how far the next one is. A capital H is 1 high. */
struct Glyph {
    std::vector<kernel::Outline> outlines;
    double advance = 0;
};

/** A TrueType font. Every read is checked, so a damaged file gives characters without outlines and nothing worse. */
class Font {
  public:
    /** Nothing when it is no TrueType font with a table of Unicode characters. */
    static std::optional<Font> read(std::string bytes);

    [[nodiscard]] bool has(char32_t character) const { return index_of(character) != 0; }
    /** A character that is not there is the box that fonts have for it. */
    [[nodiscard]] Glyph glyph(char32_t character) const;

  private:
    struct Table {
        std::size_t start = 0, length = 0;
    };
    /** A two by two table and a shift, in units of the font. */
    struct Placed {
        double xx = 1, xy = 0, yx = 0, yy = 1, dx = 0, dy = 0;
    };
    [[nodiscard]] Table table(std::string_view name) const;
    [[nodiscard]] std::uint32_t number(std::size_t at, int bytes) const;
    [[nodiscard]] double whole(std::size_t at) const; ///< Two bytes with a sign.
    [[nodiscard]] std::uint32_t index_of(char32_t character) const;
    void outlines_of(std::uint32_t index, const Placed &placed, int depth, std::vector<kernel::Outline> &outlines) const;

    std::string bytes_;
    Table characters_, places_, shapes_, widths_;
    std::uint32_t glyphs_ = 0, wide_ = 0;
    bool long_places_ = false;
    double capital_ = 0;
};

/** The font that comes with HackCAD. */
const Font &built_in_font();
/** Its name, as the list of fonts and a project have it. */
inline constexpr std::string_view BUILT_IN_FONT = "Inter Bold";
/** Its file. */
std::string_view built_in_font_file();

} // namespace core::artwork
