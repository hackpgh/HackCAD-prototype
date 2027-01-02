#include "core/carving/picture.h"
#include "core/zip.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace core::carving {
namespace {

void put(std::string &to, std::uint32_t number, int bytes) {
    for (int i = bytes - 1; i >= 0; --i)
        to += static_cast<char>(static_cast<unsigned char>(number >> (8 * i)));
}

void chunk(std::string &file, std::string_view type, std::string_view data) {
    put(file, static_cast<std::uint32_t>(data.size()), 4);
    file += type;
    file += data;
    put(file, zip::crc32(data, zip::crc32(type)), 4);
}

/** The checksum at the end of a zlib stream (RFC 1950). */
std::uint32_t adler_of(std::string_view bytes) {
    std::uint32_t a = 1, b = 0;
    for (const char byte : bytes) {
        a = (a + static_cast<unsigned char>(byte)) % 65'521;
        b = (b + a) % 65'521;
    }
    return b << 16 | a;
}

/** A zlib stream that holds the bytes as they are: every reader knows it, and it is the same on every computer. */
std::string stored(std::string_view bytes) {
    constexpr std::size_t BLOCK = 65'535;
    std::string made("\x78\x01", 2);
    for (std::size_t at = 0; at < bytes.size(); at += BLOCK) {
        const auto piece = bytes.substr(at, BLOCK);
        const auto size = static_cast<std::uint32_t>(piece.size());
        made += at + BLOCK >= bytes.size() ? '\1' : '\0';
        for (const auto number : {size, ~size}) {
            made += static_cast<char>(static_cast<unsigned char>(number));
            made += static_cast<char>(static_cast<unsigned char>(number >> 8));
        }
        made += piece;
    }
    put(made, adler_of(bytes), 4);
    return made;
}

} // namespace

// trace: R-CAM-032.C7
std::string png_file(const Depths &depths) {
    std::string rows;
    rows.reserve(depths.rows * (depths.columns * 2 + 1));
    for (std::size_t row = 0; row < depths.rows; ++row) {
        rows += '\0'; // no filter
        for (std::size_t column = 0; column < depths.columns; ++column)
            put(rows, depths.samples[row * depths.columns + column], 2);
    }
    std::string head;
    put(head, static_cast<std::uint32_t>(depths.columns), 4);
    put(head, static_cast<std::uint32_t>(depths.rows), 4);
    head += std::string("\x10\0\0\0\0", 5); // 16 bits, grey
    std::string file(PNG_HEAD);
    chunk(file, "IHDR", head);
    chunk(file, "IDAT", stored(rows));
    chunk(file, "IEND", {});
    return file;
}

} // namespace core::carving
