#include "core/eval/kept_mesh.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace eval {
namespace {

constexpr std::string_view START = "mesh1:";
constexpr std::string_view DIGITS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
/** Triangles that meet at less than about 30 degrees are one smooth surface. */
constexpr double SMOOTH = 0.866;

/** Bytes as base64, given one at a time. */
class Writer {
  public:
    explicit Writer(std::size_t bytes) : text_(START) { text_.reserve(START.size() + (bytes + 2) / 3 * 4); }

    void number(std::uint32_t value) {
        for (int shift = 0; shift < 32; shift += 8)
            byte((value >> shift) & 0xffU);
    }

    std::string end() {
        const auto left = count_;
        while (count_ != 0)
            byte(0);
        if (left != 0)
            std::fill(text_.end() - static_cast<std::ptrdiff_t>(3 - left), text_.end(), '=');
        return std::move(text_);
    }

  private:
    std::string text_;
    std::uint32_t held_ = 0;
    unsigned count_ = 0;

    void byte(std::uint32_t value) {
        held_ = (held_ << 8U) | value;
        if (++count_ < 3)
            return;
        for (int shift = 18; shift >= 0; shift -= 6)
            text_ += DIGITS[(held_ >> static_cast<unsigned>(shift)) & 63U];
        held_ = 0;
        count_ = 0;
    }
};

/** The bytes of base64; nothing when it holds anything else. */
std::optional<std::string> bytes_from(std::string_view text) {
    static const auto VALUES = [] {
        std::array<int, 256> values{};
        values.fill(-1);
        for (std::size_t i = 0; i < DIGITS.size(); ++i)
            values[static_cast<unsigned char>(DIGITS[i])] = static_cast<int>(i);
        return values;
    }();
    if (text.empty() || text.size() % 4 != 0)
        return {};
    std::size_t padding = 0;
    while (padding < 2 && text[text.size() - 1 - padding] == '=')
        ++padding;
    std::string bytes;
    bytes.reserve(text.size() / 4 * 3);
    const auto letters = text.size() - padding;
    std::uint32_t held = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const int value = i < letters ? VALUES[static_cast<unsigned char>(text[i])] : 0;
        if (value < 0)
            return {};
        held = (held << 6U) | static_cast<std::uint32_t>(value);
        if (i % 4 == 3) {
            for (int shift = 16; shift >= 0; shift -= 8)
                bytes += static_cast<char>((held >> static_cast<unsigned>(shift)) & 0xffU);
            held = 0;
        }
    }
    bytes.resize(bytes.size() - padding);
    return bytes;
}

/** Reads the numbers that a Writer wrote. */
class Reader {
  public:
    explicit Reader(std::string_view bytes) : bytes_(bytes) {}
    std::uint32_t number() {
        std::uint32_t value = 0;
        for (unsigned i = 0; i < 4; ++i)
            value |= static_cast<std::uint32_t>(static_cast<unsigned char>(bytes_[at_++])) << (8 * i);
        return value;
    }

  private:
    std::string_view bytes_;
    std::size_t at_ = 0;
};

double dot(const kernel::Vec3 &a, const kernel::Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
kernel::Vec3 minus(const kernel::Vec3 &a, const kernel::Vec3 &b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }

/** In length 1; z for one without a length. */
kernel::Vec3 unit(const kernel::Vec3 &v) {
    const double length = std::sqrt(dot(v, v));
    return length > 0 && std::isfinite(length) ? kernel::Vec3{v.x / length, v.y / length, v.z / length} : kernel::Vec3{0, 0, 1};
}

/** The lines of a mesh: its sharp edges, and those that do not have two triangles. */
std::vector<kernel::Polyline> lines_of(const KeptMesh &mesh, const std::vector<kernel::Vec3> &places, const std::vector<kernel::Vec3> &faces) {
    struct Side {
        std::uint32_t low, high, triangle;
    };
    std::vector<Side> sides;
    sides.reserve(mesh.triangles.size() * 3);
    for (std::uint32_t i = 0; i < mesh.triangles.size(); ++i)
        for (std::size_t k = 0; k < 3; ++k) {
            const auto a = mesh.triangles[i][k], b = mesh.triangles[i][(k + 1) % 3];
            sides.push_back({.low = std::min(a, b), .high = std::max(a, b), .triangle = i});
        }
    std::sort(sides.begin(), sides.end(), [](const Side &a, const Side &b) {
        return std::pair(a.low, a.high) < std::pair(b.low, b.high) || (a.low == b.low && a.high == b.high && a.triangle < b.triangle);
    });
    std::vector<kernel::Polyline> lines;
    for (std::size_t first = 0; first < sides.size();) {
        auto end = first + 1;
        while (end < sides.size() && sides[end].low == sides[first].low && sides[end].high == sides[first].high)
            ++end;
        if (end - first != 2 || dot(faces[sides[first].triangle], faces[sides[first + 1].triangle]) < SMOOTH)
            lines.push_back({{places[sides[first].low], places[sides[first].high]}, static_cast<std::uint32_t>(lines.size() + 1)});
        first = end;
    }
    return lines;
}

} // namespace

std::string mesh_text(const KeptMesh &mesh) {
    Writer out(8 + (mesh.points.size() + mesh.triangles.size()) * 12);
    out.number(static_cast<std::uint32_t>(mesh.points.size()));
    out.number(static_cast<std::uint32_t>(mesh.triangles.size()));
    for (const auto &point : mesh.points)
        for (const float number : point)
            out.number(std::bit_cast<std::uint32_t>(number));
    for (const auto &triangle : mesh.triangles)
        for (const auto corner : triangle)
            out.number(corner);
    return out.end();
}

std::optional<KeptMesh> mesh_from_text(std::string_view text) {
    if (!text.starts_with(START))
        return {};
    const auto bytes = bytes_from(text.substr(START.size()));
    if (!bytes || bytes->size() < 8)
        return {};
    Reader in(*bytes);
    const std::uint64_t points = in.number(), triangles = in.number();
    if (points == 0 || triangles == 0 || 8 + (points + triangles) * 12 != bytes->size())
        return {};
    KeptMesh mesh;
    mesh.points.resize(static_cast<std::size_t>(points));
    mesh.triangles.resize(static_cast<std::size_t>(triangles));
    for (auto &point : mesh.points)
        for (auto &number : point) {
            number = std::bit_cast<float>(in.number());
            if (!std::isfinite(number))
                return {};
        }
    for (auto &triangle : mesh.triangles)
        for (auto &corner : triangle) {
            corner = in.number();
            if (corner >= points)
                return {};
        }
    return mesh;
}

kernel::Mesh drawn_mesh(const KeptMesh &mesh, double scale, const kernel::Motion &at) {
    std::vector<kernel::Vec3> places, faces;
    places.reserve(mesh.points.size());
    for (const auto &point : mesh.points)
        places.push_back(kernel::applied(at, {point[0] * scale, point[1] * scale, point[2] * scale}));
    faces.reserve(mesh.triangles.size());
    std::vector<kernel::Vec3> smooth(places.size()); // the sum of the triangles round a point, the larger ones counting more
    for (const auto &[a, b, c] : mesh.triangles) {
        const auto u = minus(places[b], places[a]), v = minus(places[c], places[a]);
        const kernel::Vec3 across{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
        for (const auto corner : {a, b, c}) {
            smooth[corner].x += across.x;
            smooth[corner].y += across.y;
            smooth[corner].z += across.z;
        }
        faces.push_back(unit(across));
    }
    std::vector<bool> sharp(places.size());
    for (auto &normal : smooth)
        normal = unit(normal);
    for (std::size_t i = 0; i < mesh.triangles.size(); ++i)
        for (const auto corner : mesh.triangles[i])
            if (dot(smooth[corner], faces[i]) < SMOOTH)
                sharp[corner] = true;

    kernel::Mesh result;
    result.points.reserve(places.size());
    for (std::size_t i = 0; i < places.size(); ++i)
        result.points.push_back({places[i], smooth[i]});
    result.triangles.reserve(mesh.triangles.size());
    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        auto corners = mesh.triangles[i];
        for (auto &corner : corners)
            if (sharp[corner]) { // a point of its own, with the direction of this triangle
                result.points.push_back({places[corner], faces[i]});
                corner = static_cast<std::uint32_t>(result.points.size() - 1);
            }
        result.triangles.push_back({corners, 1});
    }
    result.edges = lines_of(mesh, places, faces);
    return result;
}

} // namespace eval
