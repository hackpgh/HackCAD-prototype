// Reads STL files and looks at their triangles, for the tests of the export: shares no code with it (R-XCH-002 TC-2).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <map>
#include <numbers>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace stl {

using Point = std::array<double, 3>;
using Facet = std::array<Point, 3>;

struct File {
    std::vector<Facet> facets;
    std::vector<Point> normals; // as the file has them
};

inline Point minus(const Point &a, const Point &b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
inline double dot(const Point &a, const Point &b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline Point cross(const Point &a, const Point &b) {
    return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}
inline double length(const Point &a) { return std::sqrt(dot(a, a)); }
inline Point normal(const Facet &f) { return cross(minus(f[1], f[0]), minus(f[2], f[0])); }

// The numbers of the file are little-endian whatever the computer is.
inline std::uint32_t number_at(const std::string &bytes, std::size_t at) {
    std::uint32_t result = 0;
    for (std::size_t i = 0; i < 4; ++i)
        result |= static_cast<std::uint32_t>(static_cast<unsigned char>(bytes.at(at + i))) << (8 * i);
    return result;
}

inline float float_at(const std::string &bytes, std::size_t at) {
    const auto bits = number_at(bytes, at);
    float result = 0;
    std::memcpy(&result, &bits, sizeof result);
    return result;
}

inline File read_binary(const std::string &bytes) {
    File file;
    const auto count = number_at(bytes, 80);
    if (bytes.size() != 84 + std::size_t{50} * count)
        throw std::runtime_error("The size of the file is not that of its triangles.");
    for (std::size_t i = 0; i < count; ++i) {
        const auto vector_at = [&](std::size_t which) {
            const std::size_t at = 84 + 50 * i + 12 * which;
            return Point{float_at(bytes, at), float_at(bytes, at + 4), float_at(bytes, at + 8)};
        };
        file.normals.push_back(vector_at(0));
        file.facets.push_back({vector_at(1), vector_at(2), vector_at(3)});
    }
    return file;
}

inline File read_ascii(const std::string &text) {
    File file;
    std::istringstream words(text);
    std::string word;
    Facet facet{};
    std::size_t corner = 0;
    const auto point = [&] {
        Point result{};
        for (double &number : result) {
            words >> word;
            number = std::stod(word);
        }
        return result;
    };
    while (words >> word) {
        if (word == "normal")
            file.normals.push_back(point());
        else if (word == "vertex")
            facet.at(corner++) = point();
        else if (word == "endfacet") {
            file.facets.push_back(facet);
            corner = 0;
        }
    }
    return file;
}

// What the triangles are, taking corners as one only when all their numbers are the same.
struct Facts {
    std::size_t open = 0;    // sides that have not exactly one other of the opposite direction
    std::size_t flat = 0;    // triangles without an area
    double volume = 0;       // with its sign: more than 0 when the triangles face outward
    double sharpest = 0;     // the largest angle between two neighbours below `smooth`, in degrees
    double worst_normal = 0; // how far a normal of the file is from that of its triangle
    Point low{std::numeric_limits<double>::max(), std::numeric_limits<double>::max(), std::numeric_limits<double>::max()};
    Point high{std::numeric_limits<double>::lowest(), std::numeric_limits<double>::lowest(), std::numeric_limits<double>::lowest()};
};

inline Facts look_at(const File &file, double smooth = 50) {
    Facts facts;
    std::map<std::pair<Point, Point>, std::vector<std::size_t>> sides;
    for (std::size_t i = 0; i < file.facets.size(); ++i) {
        const auto &f = file.facets[i];
        const auto n = normal(f);
        const double longest = std::max({length(minus(f[1], f[0])), length(minus(f[2], f[1])), length(minus(f[0], f[2]))});
        if (!(length(n) > 1e-7 * longest)) // no height above rounding
            ++facts.flat;
        else {
            const auto off = minus(file.normals.at(i), Point{n[0] / length(n), n[1] / length(n), n[2] / length(n)});
            facts.worst_normal = std::max(facts.worst_normal, length(off));
        }
        facts.volume += dot(f[0], cross(f[1], f[2])) / 6;
        for (std::size_t k = 0; k < 3; ++k) {
            sides[{f[k], f[(k + 1) % 3]}].push_back(i);
            for (std::size_t axis = 0; axis < 3; ++axis) {
                facts.low[axis] = std::min(facts.low[axis], f[k][axis]);
                facts.high[axis] = std::max(facts.high[axis], f[k][axis]);
            }
        }
    }
    for (const auto &[ends, own] : sides) {
        const auto back = sides.find({ends.second, ends.first});
        if (own.size() != 1 || back == sides.end() || back->second.size() != 1) {
            facts.open += own.size();
            continue;
        }
        const auto a = normal(file.facets[own[0]]), b = normal(file.facets[back->second[0]]);
        const double angle = std::atan2(length(cross(a, b)), dot(a, b)) * 180 / std::numbers::pi;
        if (angle < smooth)
            facts.sharpest = std::max(facts.sharpest, angle);
    }
    return facts;
}

} // namespace stl
