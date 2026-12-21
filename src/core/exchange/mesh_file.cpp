#include "core/exchange/mesh_file.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace core::exchange {
namespace {

using Point = std::array<float, 3>;

constexpr std::size_t HEADER = 84, RECORD = 50; // of a binary STL file: what is before the triangles, and one of them
/** How many triangles or lines are read between two looks at the watch. */
constexpr std::size_t LOOK = std::size_t{1} << 15;

constexpr const char *STOPPED = kernel::STEP_STOPPED.data();
constexpr const char *CUT_OFF = "Its end is missing. Maybe it was not copied or downloaded completely.";
constexpr const char *DAMAGED = "Its text is damaged.";

struct PointHash {
    std::size_t operator()(const Point &point) const {
        std::uint64_t mixed = 0;
        for (const float part : point) {
            mixed = (mixed ^ std::bit_cast<std::uint32_t>(part)) * 0x9E3779B97F4A7C15ULL;
            mixed ^= mixed >> 29;
        }
        return static_cast<std::size_t>(mixed);
    }
};

/** Gives equal points one number. */
class Corners {
  public:
    explicit Corners(std::vector<Point> &points) : points_(points) {}
    std::uint32_t number_of(Point point) {
        for (float &part : point)
            part += 0.0F; // -0 becomes 0
        const auto [found, added] = numbers_.emplace(point, static_cast<std::uint32_t>(points_.size()));
        if (added)
            points_.push_back(point);
        return found->second;
    }

  private:
    std::vector<Point> &points_;
    std::unordered_map<Point, std::uint32_t, PointHash> numbers_;
};

std::uint32_t number_at(std::string_view bytes, std::size_t at) { // little-endian whatever the computer is
    std::uint32_t result = 0;
    for (std::size_t i = 0; i < 4; ++i)
        result |= static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[at + i])) << (8 * i);
    return result;
}

bool stop(const kernel::Watch &watch, std::size_t done, std::size_t all) {
    return watch && watch(static_cast<double>(done) / static_cast<double>(std::max<std::size_t>(all, 1)));
}

MeshRead read_binary(std::string_view bytes, std::size_t count, const kernel::Watch &watch) {
    if (count > MOST_TRIANGLES)
        return too_many_triangles(count);
    MeshFile result;
    result.triangles.reserve(count);
    Corners corners(result.points);
    for (std::size_t i = 0; i < count; ++i) {
        if (i % LOOK == 0 && stop(watch, i, count))
            return Refusal{STOPPED};
        std::array<std::uint32_t, 3> triangle{};
        for (std::size_t corner = 0; corner < 3; ++corner) {
            Point point{};
            for (std::size_t axis = 0; axis < 3; ++axis)
                point[axis] = std::bit_cast<float>(number_at(bytes, HEADER + RECORD * i + 12 + 12 * corner + 4 * axis));
            if (!std::isfinite(point[0]) || !std::isfinite(point[1]) || !std::isfinite(point[2]))
                return Refusal{"Its numbers are damaged."};
            triangle[corner] = corners.number_of(point);
        }
        result.triangles.push_back(triangle);
    }
    return checked_mesh(std::move(result));
}

bool is_blank(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f'; }

void skip_blanks(std::string_view &text) {
    while (!text.empty() && is_blank(text.front()))
        text.remove_prefix(1);
}

/** The next word, up to a blank; empty at the end. */
std::string_view take_word(std::string_view &text) {
    skip_blanks(text);
    std::size_t length = 0;
    while (length < text.size() && !is_blank(text[length]))
        ++length;
    const auto word = text.substr(0, length);
    text.remove_prefix(length);
    return word;
}

/** Whether a word is another in small letters, whatever its own are. */
bool is(std::string_view word, std::string_view small_letters) {
    return std::equal(word.begin(), word.end(), small_letters.begin(), small_letters.end(),
                      [](char a, char b) { return (a >= 'A' && a <= 'Z' ? static_cast<char>(a - 'A' + 'a') : a) == b; });
}

std::optional<Point> take_point(std::string_view &text) {
    Point result{};
    for (float &part : result) {
        const auto number = take_number(text);
        if (!number)
            return {};
        part = static_cast<float>(*number);
    }
    return result;
}

MeshRead read_text(std::string_view bytes, const kernel::Watch &watch) {
    MeshFile result;
    Corners corners(result.points);
    std::array<std::uint32_t, 3> triangle{};
    std::size_t corner = 0, count = 0, words = 0;
    bool ended = false;
    for (auto text = bytes;;) {
        if (++words % LOOK == 0 && stop(watch, bytes.size() - text.size(), bytes.size()))
            return Refusal{STOPPED};
        const auto word = take_word(text);
        if (word.empty())
            break;
        if (is(word, "vertex")) {
            const auto point = take_point(text);
            if (!point || corner == 3)
                return Refusal{text.size() < 64 ? CUT_OFF : DAMAGED};
            triangle.at(corner++) = count < MOST_TRIANGLES ? corners.number_of(*point) : 0;
        } else if (is(word, "endfacet")) {
            if (corner != 3)
                return Refusal{DAMAGED};
            corner = 0;
            if (++count <= MOST_TRIANGLES)
                result.triangles.push_back(triangle);
        } else {
            ended = is(word, "endsolid") || (ended && !is(word, "solid"));
        }
    }
    if (count > MOST_TRIANGLES)
        return too_many_triangles(count);
    if (!ended)
        return Refusal{count ? CUT_OFF : "It isn't an STL file."};
    return checked_mesh(std::move(result));
}

} // namespace

std::optional<double> take_number(std::string_view &text) {
    skip_blanks(text);
    auto rest = text;
    const auto take = [&](char c) {
        const bool there = !rest.empty() && rest.front() == c;
        if (there)
            rest.remove_prefix(1);
        return there;
    };
    const auto is_digit = [&] { return !rest.empty() && rest.front() >= '0' && rest.front() <= '9'; };
    const bool negative = take('-');
    if (!negative)
        take('+');
    std::uint64_t digits = 0;
    int exponent = 0, seen = 0;
    const auto take_digits = [&](bool after_point) {
        for (; is_digit(); rest.remove_prefix(1), ++seen) {
            const bool fits = digits < 100000000000000000ULL; // more digits than a double holds are left out
            if (fits)
                digits = digits * 10 + static_cast<std::uint64_t>(rest.front() - '0');
            exponent += (fits ? 0 : 1) - (after_point ? 1 : 0);
        }
    };
    take_digits(false);
    if (take('.'))
        take_digits(true);
    if (seen == 0)
        return {};
    if (take('e') || take('E')) {
        const bool below = take('-');
        if (!below)
            take('+');
        if (!is_digit())
            return {};
        int given = 0;
        for (; is_digit(); rest.remove_prefix(1))
            given = std::min(given * 10 + (rest.front() - '0'), 100000);
        exponent += below ? -given : given;
    }
    const double size = digits == 0 ? 0 : static_cast<double>(digits) * std::pow(10.0, exponent);
    if (!(size <= static_cast<double>(std::numeric_limits<float>::max())))
        return {};
    text = rest;
    return negative ? -size : size;
}

Refusal too_many_triangles(std::size_t count) {
    const auto grouped = [](std::size_t number) {
        auto text = std::to_string(number);
        for (std::size_t at = text.size(); at > 3; at -= 3)
            text.insert(at - 3, ",");
        return text;
    };
    return Refusal{"It has " + grouped(count) + " triangles, and HackCAD reads up to " + grouped(MOST_TRIANGLES) +
                   ". Make it simpler in the program that it came from."};
}

MeshRead checked_mesh(MeshFile mesh) {
    std::erase_if(mesh.triangles, [](const auto &t) { return t[0] == t[1] || t[1] == t[2] || t[2] == t[0]; });
    if (mesh.triangles.empty())
        return Refusal{"It holds no triangles."};
    constexpr double FARTHEST = 1e6; // the kernel's limit in mm; larger units only make it farther
    const double unit = std::max(mesh.unit.value_or(1), 1.0);
    for (const auto &point : mesh.points)
        for (const float part : point)
            if (!(std::abs(static_cast<double>(part)) * unit <= FARTHEST))
                return Refusal{"It is larger than 1 km, or that far from its zero point."};
    return mesh;
}

MeshRead read_stl(std::string_view bytes, const kernel::Watch &watch) {
    auto start = bytes;
    const bool says_solid = is(take_word(start), "solid");
    if (bytes.size() >= HEADER) {
        const std::size_t count = number_at(bytes, HEADER - 4);
        const auto whole = HEADER + RECORD * count;
        // Some programs add bytes behind the triangles; a text that says `solid` is only taken for binary when the size fits exactly.
        if (whole == bytes.size() || (!says_solid && count > 0 && whole < bytes.size()))
            return read_binary(bytes, count, watch);
        if (!says_solid && whole - bytes.size() < whole / 2 + RECORD * 1000 && whole > bytes.size())
            return Refusal{CUT_OFF};
    }
    return says_solid ? read_text(bytes, watch) : MeshRead(Refusal{"It isn't an STL file."});
}

MeshRead read_obj(std::string_view bytes, const kernel::Watch &watch) {
    MeshFile result;
    std::vector<std::uint32_t> face;
    std::size_t count = 0, lines = 0;
    for (auto rest = bytes; !rest.empty();) {
        if (++lines % LOOK == 0 && stop(watch, bytes.size() - rest.size(), bytes.size()))
            return Refusal{STOPPED};
        auto end = rest.find('\n');
        while (end != std::string_view::npos && end > 0 && (rest[end - 1] == '\\' || (end > 1 && rest[end - 1] == '\r' && rest[end - 2] == '\\')))
            end = rest.find('\n', end + 1); // a line that goes on in the next
        auto line = rest.substr(0, end);
        rest.remove_prefix(end == std::string_view::npos ? rest.size() : end + 1);
        if (line.find('\0') != std::string_view::npos)
            return Refusal{"It isn't an OBJ file."};
        const auto kind = take_word(line);
        if (kind == "v") {
            const auto point = take_point(line);
            if (!point)
                return Refusal{rest.empty() ? CUT_OFF : DAMAGED};
            if (result.points.size() < 3 * MOST_TRIANGLES)
                result.points.push_back(*point);
        } else if (kind == "f") {
            face.clear();
            for (auto word = take_word(line); !word.empty() && word.front() != '#'; word = take_word(line)) {
                if (word == "\\")
                    continue;
                const auto number = take_number(word); // of the corner; what is behind a slash is not needed
                const auto known = static_cast<double>(result.points.size());
                const double at = !number ? 0 : *number < 0 ? known + 1 + *number : *number;
                if (!(at >= 1 && at <= known) || at != std::floor(at))
                    return Refusal{"One of its faces has a corner that isn't there."};
                face.push_back(static_cast<std::uint32_t>(at) - 1);
            }
            for (std::size_t i = 2; i < face.size(); ++i)
                if (++count <= MOST_TRIANGLES)
                    result.triangles.push_back({face[0], face[i - 1], face[i]});
        }
    }
    if (count > MOST_TRIANGLES)
        return too_many_triangles(count);
    if (result.points.empty())
        return Refusal{"It isn't an OBJ file."};
    return checked_mesh(std::move(result));
}

} // namespace core::exchange
