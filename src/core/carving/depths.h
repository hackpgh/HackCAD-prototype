/**
 * @file
 * A depth picture (R-CAM-031, R-CAM-032): how high a carving is on a grid of samples, in 16 bits, from a picture or from above a
 * model. It has nothing to do with the height map of a circuit board (cam/height_map.h), which a probe measures, and artwork that is
 * raised or sunk by one depth is kernel/relief.h.
 */
#pragma once

#include "core/json.h"
#include "core/refusal.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::carving {

/** As many samples as a project keeps of one picture, about a million; a larger picture is reduced to them. */
inline constexpr std::size_t MOST_SAMPLES = std::size_t{1} << 20;
/** R-CAM-031 C10. */
inline constexpr std::uint64_t MOST_PIXELS = 100'000'000;
/** The longest side of a picture. */
inline constexpr std::size_t MOST_ACROSS = 65'535;
/** The largest value of a sample. */
inline constexpr std::uint16_t WHITE = 65'535;

/** What a depth picture has. The first and the last sample of a row are at its edges. */
struct Depths {
    std::size_t columns = 0, rows = 0;  ///< At least 2 each.
    std::vector<std::uint16_t> samples; ///< By rows, the top one first.
    double across = 0, down = 0;        ///< How wide and high it was, in pixels or in mm: its proportions.
    std::uint32_t levels = 65'536;      ///< How many shades its file can have.
    bool coloured = false;              ///< It had colours, which were turned to grey.
    bool see_through = false;           ///< Parts of it were see-through, which count as black.
};

/** How a value on a line comes from the samples of that line: the first one and the share of it and of those after it. */
struct Mix {
    std::size_t first = 0;
    std::vector<double> shares; ///< They add up to 1, and none is below 0: no value can leave the range of the samples.
};

/**
 * The values at places along a line of samples, counted in samples from the first one. Each is a mean over `radius` samples to both
 * sides, less towards the ends, so that an even slope stays exactly as it is.
 */
std::vector<Mix> mixes(std::size_t samples, const std::vector<double> &places, double radius);

/** Values by rows, `across.size()` in each of `down.size()` rows, from samples by rows of `columns`. */
std::vector<double> mixed(const std::vector<double> &samples, std::size_t columns, const std::vector<Mix> &across, const std::vector<Mix> &down);

/** Takes the pixels of a picture in any order and gives the samples that are kept, so that a large picture needs no memory. */
class Reducer {
  public:
    /** For a picture of this size, of which `most` samples are kept. */
    Reducer(std::size_t width, std::size_t height, std::size_t most = MOST_SAMPLES);

    /** Adds a row of the picture from 0 to WHITE; pixels that come later in another call are 0 in it. */
    void add(std::size_t row, std::span<const std::uint16_t> pixels);

    /** The samples, after all rows. */
    Depths take();

  private:
    /** What a row of the picture goes into. */
    struct Share {
        std::size_t row;
        double share;
    };
    std::size_t width_, height_, columns_, rows_;
    std::vector<Mix> across_;
    std::vector<std::vector<Share>> down_;
    std::vector<double> sums_, line_;
};

/** As the project keeps it, for `depths` of the command `add_carved_relief`. */
std::string kept_text(const Depths &depths);
/** The other way round; nothing for a text that is damaged. */
std::optional<Depths> depths_from(const std::string &text);

/** `depth_report` of the schema. */
json::Value report_json(const Depths &depths);

/** Why a picture of this size is refused; nothing when it is not. Asked before anything of it is unpacked. */
std::optional<Refusal> refused_size(std::uint64_t width, std::uint64_t height);

/** Told how much is done, from 0 to 1; whether to stop. */
using Progress = std::function<bool(double)>;

/**
 * Reads a PNG or TIFF file from its first bytes on (C1 to C3, C10); what it is called does not matter. Nothing of what it says about
 * itself besides its pixels is looked at. An empty reason means that it was stopped.
 */
std::variant<Depths, Refusal> read_picture(std::string bytes, const Progress &progress);

/** Pixels of 8 bits for red, green and blue, as the shell reads a JPEG file with the system. `stride` is from row to row, in bytes. */
std::variant<Depths, Refusal> from_pixels(std::span<const unsigned char> rgb, std::size_t width, std::size_t height, std::size_t stride);

/** A PNG file with 16 bits for each sample (R-CAM-032 C7); equal samples give equal bytes on every computer. */
std::string png_file(const Depths &depths);

/** The grey of a colour, by how bright an eye sees it (C2): ITU-R BT.601. */
constexpr std::uint16_t grey_of(std::uint32_t red, std::uint32_t green, std::uint32_t blue) {
    return static_cast<std::uint16_t>((19595U * red + 38470U * green + 7471U * blue + 32768U) >> 16);
}

} // namespace core::carving
