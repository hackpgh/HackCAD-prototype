/**
 * @file
 * The readers of picture files for depths.h. The bytes come from anywhere: every size in them is checked before it is used.
 */
#pragma once

#include "core/carving/depths.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::carving {

/** The refusals that all readers share. */
Refusal incomplete_picture();
Refusal damaged_picture();
Refusal stopped_picture();

/** One pixel with 16 bits for each of its values. */
struct Pixel {
    std::uint32_t red = 0, green = 0, blue = 0;
    std::uint32_t alpha = WHITE; ///< 0 is see-through.
};

/** Rows of pixels on their way to a Reducer, and what they have in common. */
class Rows {
  public:
    Rows(std::size_t width, std::size_t height) : reducer_(width, height), line_(width) {}

    void put(std::size_t column, const Pixel &pixel) {
        coloured_ = coloured_ || pixel.red != pixel.green || pixel.green != pixel.blue;
        std::uint32_t grey = grey_of(pixel.red, pixel.green, pixel.blue);
        fine_ = fine_ || pixel.red % 257 || pixel.green % 257 || pixel.blue % 257;
        if (pixel.alpha != WHITE) {
            see_through_ = true;
            grey = static_cast<std::uint32_t>((static_cast<std::uint64_t>(grey) * pixel.alpha + WHITE / 2) / WHITE);
        }
        line_[column] = static_cast<std::uint16_t>(grey);
    }
    /** Ends a row; the pixels that were not put are 0. */
    void end(std::size_t row) {
        reducer_.add(row, line_);
        line_.assign(line_.size(), 0);
    }
    /** The picture; `levels` is how many shades its kind of file can have. */
    Depths take(std::uint32_t levels) {
        auto made = reducer_.take();
        made.levels = levels > 256 && !fine_ ? 256 : levels; // 8 bits that were saved as 16
        made.coloured = coloured_;
        made.see_through = see_through_;
        return made;
    }

  private:
    Reducer reducer_;
    std::vector<std::uint16_t> line_;
    bool coloured_ = false, see_through_ = false, fine_ = false;
};

/** What is packed after the two bytes that a zlib stream (RFC 1950) starts with; empty when it starts otherwise. */
std::string_view after_zlib_head(std::string_view bytes);

std::variant<Depths, Refusal> read_png(std::string bytes, const Progress &progress);
std::variant<Depths, Refusal> read_tiff(std::string_view bytes, const Progress &progress);

/** What a PNG file starts with. */
inline constexpr std::string_view PNG_HEAD{"\x89PNG\r\n\x1a\n", 8};

} // namespace core::carving
