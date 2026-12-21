#include "core/exchange/stl.h"

#include <array>
#include <bit>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace core::exchange {
namespace {

using Point = std::array<float, 3>;

/** Must not start with `solid`: that is how programs tell a text file. */
constexpr std::string_view HEADER = "Binary STL made by HackCAD";
constexpr std::size_t HEADER_SIZE = 80, FACET_SIZE = 50;

/** Four bytes, the lowest first on every computer. */
void add_number(std::string &bytes, std::uint32_t number) {
    for (int shift = 0; shift < 32; shift += 8)
        bytes += static_cast<char>((number >> shift) & 0xFF);
}

/** The same number without the sign of a zero, which differs between ways to compute it. */
float plain(float number) { return number == 0 ? 0.0F : number; }

void add_binary(std::string &bytes, const std::array<Point, 4> &facet) {
    for (const auto &point : facet)
        for (const float number : point)
            add_number(bytes, std::bit_cast<std::uint32_t>(plain(number)));
    bytes.append(2, '\0');
}

void add_text(std::string &bytes, const Point &point) {
    for (const float number : point) {
        std::array<char, 32> digits{};
        const auto end = std::to_chars(digits.data(), digits.data() + digits.size(), plain(number), std::chars_format::scientific);
        bytes += ' ';
        bytes.append(digits.data(), end.ptr);
    }
    bytes += '\n';
}

void add_ascii(std::string &bytes, const std::array<Point, 4> &facet) {
    bytes += "  facet normal";
    add_text(bytes, facet[0]);
    bytes += "    outer loop\n";
    for (std::size_t k = 1; k < facet.size(); ++k) {
        bytes += "      vertex";
        add_text(bytes, facet[k]);
    }
    bytes += "    endloop\n  endfacet\n";
}

Point in_unit(const Point &point, bool inches) {
    if (!inches)
        return point;
    constexpr double INCH = 25.4;
    return {static_cast<float>(point[0] / INCH), static_cast<float>(point[1] / INCH), static_cast<float>(point[2] / INCH)};
}

} // namespace

std::size_t binary_stl_size(std::size_t triangles) { return HEADER_SIZE + 4 + FACET_SIZE * triangles; }

std::string write_stl(const std::vector<const Facets *> &bodies, const StlOptions &options) {
    std::size_t count = 0;
    for (const auto *body : bodies)
        count += body->triangles.size();
    std::string bytes;
    if (options.ascii) {
        bytes = "solid HackCAD\n";
    } else {
        bytes.reserve(binary_stl_size(count));
        bytes = HEADER;
        bytes.resize(HEADER_SIZE, '\0');
        add_number(bytes, static_cast<std::uint32_t>(count));
    }
    for (const auto *body : bodies)
        for (const auto &[a, b, c] : body->triangles) {
            const auto &points = body->points;
            const auto normal = facing(points[a], points[b], points[c]);
            const std::array<Point, 4> facet{
                Point{static_cast<float>(normal.x), static_cast<float>(normal.y), static_cast<float>(normal.z)},
                in_unit(points[a], options.inches), in_unit(points[b], options.inches), in_unit(points[c], options.inches)};
            if (options.ascii)
                add_ascii(bytes, facet);
            else
                add_binary(bytes, facet);
        }
    if (options.ascii)
        bytes += "endsolid HackCAD\n";
    return bytes;
}

} // namespace core::exchange
