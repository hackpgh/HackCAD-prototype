/**
 * @file
 * Picture files for the tests of depth pictures, written here byte by byte so that the reader is not checked against the writer of HackCAD.
 */
#pragma once

#include "core/carving/depths.h"
#include "core/zip.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

namespace pictures {

using core::carving::Depths;
/** A value of a pixel: of a column, a row and a channel. */
using Value = std::function<unsigned(std::size_t, std::size_t, std::size_t)>;

inline std::string big(std::uint32_t number, int bytes) {
    std::string made;
    for (int i = bytes - 1; i >= 0; --i)
        made += static_cast<char>(static_cast<unsigned char>(number >> (8 * i)));
    return made;
}

inline std::string chunk(const std::string &type, const std::string &data) {
    return big(static_cast<std::uint32_t>(data.size()), 4) + type + data + big(zip::crc32(type + data), 4);
}

/** Deflate without packing, with the two bytes of zlib in front. The checksum at the end is not looked at. */
inline std::string stored(const std::string &bytes) {
    std::string made("\x78\x01", 2);
    for (std::size_t at = 0; at < bytes.size(); at += 65'535) {
        const auto piece = bytes.substr(at, 65'535);
        const auto size = static_cast<std::uint32_t>(piece.size());
        made += at + piece.size() == bytes.size() ? '\1' : '\0';
        for (const auto number : {size, ~size}) {
            made += static_cast<char>(static_cast<unsigned char>(number));
            made += static_cast<char>(static_cast<unsigned char>(number >> 8));
        }
        made += piece;
    }
    return made + "----";
}

struct Png {
    std::uint32_t width = 0, height = 0;
    unsigned bits = 8, kind = 0;
    unsigned interlaced = 0;
    std::string before = {}; ///< Chunks before the pixels.
};

inline std::string head_of(const Png &png) {
    return chunk("IHDR", big(png.width, 4) + big(png.height, 4) + big(png.bits, 1) + big(png.kind, 1) + std::string(2, '\0') + big(png.interlaced, 1));
}
inline const std::string PNG_START{"\x89PNG\r\n\x1a\n"};

inline unsigned channels_of(unsigned kind) { return kind == 2 ? 3 : kind == 4 ? 2 : kind == 6 ? 4 : 1; }

/** The bytes of a row, without its filter. */
inline std::string packed_row(const Png &png, const std::vector<std::size_t> &columns, std::size_t y, const Value &value) {
    std::string row;
    unsigned hold = 0, held = 0;
    for (const auto x : columns)
        for (unsigned c = 0; c < channels_of(png.kind); ++c) {
            if (png.bits == 16) {
                row += big(value(x, y, c), 2);
                continue;
            }
            hold = hold << png.bits | value(x, y, c);
            held += png.bits;
            if (held == 8) {
                row += static_cast<char>(static_cast<unsigned char>(hold));
                hold = held = 0;
            }
        }
    if (held)
        row += static_cast<char>(static_cast<unsigned char>(hold << (8 - held)));
    return row;
}

/** Every filter by turns, as the standard describes them for a writer. */
inline std::string filtered(const std::string &row, const std::string &above, unsigned filter, std::size_t back) {
    std::string made(1, static_cast<char>(filter));
    for (std::size_t i = 0; i < row.size(); ++i) {
        const auto at = [](const std::string &of, std::size_t k) { return static_cast<int>(static_cast<unsigned char>(of[k])); };
        const int a = i >= back ? at(row, i - back) : 0, b = above.empty() ? 0 : at(above, i), c = i >= back && !above.empty() ? at(above, i - back) : 0;
        const int guess = a + b - c, pa = std::abs(guess - a), pb = std::abs(guess - b), pc = std::abs(guess - c);
        const int paeth = pa <= pb && pa <= pc ? a : pb <= pc ? b : c;
        const std::vector<int> less{0, a, b, (a + b) / 2, paeth};
        made += static_cast<char>(static_cast<unsigned char>(at(row, i) - less[filter]));
    }
    return made;
}

inline std::string pixels_of(const Png &png, const Value &value) {
    std::string all;
    const std::size_t back = std::max(1U, channels_of(png.kind) * png.bits / 8);
    const auto pass = [&](std::size_t x0, std::size_t y0, std::size_t dx, std::size_t dy) {
        std::vector<std::size_t> columns;
        for (std::size_t x = x0; x < png.width; x += dx)
            columns.push_back(x);
        std::string above;
        unsigned filter = 0;
        if (!columns.empty())
            for (std::size_t y = y0; y < png.height; y += dy, filter = (filter + 1) % 5) {
                const auto row = packed_row(png, columns, y, value);
                all += filtered(row, above, filter, back);
                above = row;
            }
    };
    if (!png.interlaced)
        pass(0, 0, 1, 1);
    else {
        pass(0, 0, 8, 8);
        pass(4, 0, 8, 8);
        pass(0, 4, 4, 8);
        pass(2, 0, 4, 4);
        pass(0, 2, 2, 4);
        pass(1, 0, 2, 2);
        pass(0, 1, 1, 2);
    }
    return all;
}

inline std::string file_of(const Png &png, const Value &value) {
    return PNG_START + head_of(png) + png.before + chunk("IDAT", stored(pixels_of(png, value))) + chunk("IEND", "");
}

/** Grey from black at the left to white at the right. */
inline std::string ramp_png(std::uint32_t width, std::uint32_t height, unsigned bits) {
    const double most = (1U << bits) - 1;
    return file_of({.width = width, .height = height, .bits = bits}, [=](std::size_t x, std::size_t, std::size_t) {
        return static_cast<unsigned>(static_cast<double>(x) * most / (width - 1) + 0.5);
    });
}

/** A TIFF file with one picture, without packing unless `packed` gives the strip. */
struct Tiff {
    std::uint32_t width = 0, height = 0;
    unsigned bits = 8, channels = 1, shades = 1;
    bool little = true;
    std::uint32_t rows = 0; ///< For each strip; all when 0.
    unsigned packing = 1, predictor = 1;
    std::string packed = {};
    std::vector<std::pair<unsigned, unsigned>> more = {}; ///< Tags with one short value each; they replace those of the same number.
};

inline std::string file_of(const Tiff &tiff, const Value &value) {
    const auto number = [&](std::uint32_t of, int bytes) {
        auto made = big(of, bytes);
        return tiff.little ? std::string(made.rbegin(), made.rend()) : made;
    };
    const auto rows = tiff.rows ? tiff.rows : tiff.height;
    std::string data;
    std::vector<std::uint32_t> at, size;
    for (std::uint32_t top = 0; top < tiff.height; top += rows) {
        at.push_back(static_cast<std::uint32_t>(8 + data.size()));
        std::string strip;
        for (std::uint32_t y = top; y < std::min(top + rows, tiff.height) && tiff.packed.empty(); ++y)
            for (std::uint32_t x = 0; x < tiff.width; ++x)
                for (unsigned c = 0; c < tiff.channels; ++c)
                    strip += number(value(x, y, c) - (tiff.predictor == 2 && x ? value(x - 1, y, c) : 0), static_cast<int>(tiff.bits / 8));
        strip = !tiff.packed.empty() ? tiff.packed : tiff.packing == 8 ? stored(strip) : strip;
        size.push_back(static_cast<std::uint32_t>(strip.size()));
        data += strip + std::string(strip.size() % 2, '\0');
    }
    std::string beyond;
    std::map<unsigned, std::string> tags;
    const auto lists = static_cast<std::uint32_t>(8 + data.size());
    const auto tag = [&](unsigned name, const std::vector<std::uint32_t> &values, int bytes) {
        std::string all;
        for (const auto one : values)
            all += number(one, bytes);
        std::string entry = number(name, 2) + number(bytes == 2 ? 3 : 4, 2) + number(static_cast<std::uint32_t>(values.size()), 4);
        if (all.size() > 4) {
            entry += number(static_cast<std::uint32_t>(lists + beyond.size()), 4);
            beyond += all;
        } else {
            entry += all + std::string(4 - all.size(), '\0');
        }
        tags[name] = entry;
    };
    tag(256, {tiff.width}, 4);
    tag(257, {tiff.height}, 4);
    tag(258, std::vector<std::uint32_t>(tiff.channels, tiff.bits), 2);
    tag(259, {tiff.packing}, 2);
    tag(262, {tiff.shades}, 2);
    tag(273, at, 4);
    tag(277, {tiff.channels}, 2);
    tag(278, {rows}, 4);
    tag(279, size, 4);
    tag(317, {tiff.predictor}, 2);
    for (const auto &[name, one] : tiff.more)
        tag(name, {one}, 2);
    std::string made = (tiff.little ? std::string("II*\0", 4) : std::string("MM\0*", 4)) + number(static_cast<std::uint32_t>(lists + beyond.size()), 4);
    made += data + beyond + number(static_cast<std::uint32_t>(tags.size()), 2);
    for (const auto &[name, entry] : tags)
        made += entry;
    return made + std::string(4, '\0');
}

/** What is read of a file. */
inline Depths read(const std::string &file) {
    const auto made = core::carving::read_picture(file, {});
    const auto *refusal = std::get_if<core::Refusal>(&made);
    EXPECT_EQ(refusal ? refusal->reason : "", "");
    return refusal ? Depths() : std::get<Depths>(made);
}

/** Why a file is refused; empty when it is not. */
inline std::string refusal_of(const std::string &file) {
    const auto made = core::carving::read_picture(file, {});
    const auto *refusal = std::get_if<core::Refusal>(&made);
    return refusal ? refusal->reason : "";
}

} // namespace pictures
