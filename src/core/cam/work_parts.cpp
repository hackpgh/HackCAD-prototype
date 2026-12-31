#include "core/cam/work_parts.h"

#include "core/cam/feeds.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {

using cutting::Piece;
using cutting::Point;

std::optional<double> number_in(const json::Object &object, const char *name) {
    const auto found = object.find(name);
    const auto *number = found == object.end() ? nullptr : found->second.as<double>();
    return number ? std::optional(*number) : std::nullopt;
}

double rounded(double value) { return std::round(value * 1e5) / 1e5 + 0.0; }

Space sorted(const Space &room) {
    const auto place = [](Point p) { return std::pair{rounded(p.x), rounded(p.y)}; };
    auto rings = room.rings();
    for (auto &ring : rings)
        std::ranges::rotate(ring, std::ranges::min_element(ring, {}, [&](const Piece &one) { return place(one.from); }));
    std::ranges::stable_sort(rings.begin() + (rings.empty() ? 0 : 1), rings.end(), {}, [&](const Ring &ring) { return place(ring.front().from); });
    return Space(std::move(rings));
}

void add(eval::Hasher &hash, const std::vector<Ring> &rings) {
    for (const auto &ring : rings) {
        hash.add(static_cast<std::uint64_t>(ring.size()));
        for (const auto &one : ring) {
            hash.add(static_cast<std::uint64_t>(one.form));
            for (const double value : {one.from.x, one.from.y, one.to.x, one.to.y, one.centre.x, one.centre.y, one.sweep})
                hash.add(rounded(value));
        }
    }
}

void add(eval::Hasher &hash, const Cutter &cutter, const Depths &depths) {
    for (const double value : {cutter.radius, cutter.centre_cutting ? 1.0 : 0.0, depths.top, depths.floor, depths.per_pass})
        hash.add(rounded(value));
}

double feed_of(const Move &move, double from_z, const Numbers &numbers) {
    const bool down = move.motion == Motion::plunge || (move.motion == Motion::ramp && move.z < from_z);
    return down ? std::min(*numbers.plunge, *numbers.feed) : *numbers.feed;
}

std::optional<double> time_of(const Path &path, const Numbers &numbers, const Limits &limits) {
    if (!numbers.feed || !numbers.plunge)
        return {};
    double minutes = 0;
    Point at = path.moves.empty() ? Point{} : path.moves.front().to;
    double z = path.moves.empty() ? 0 : path.moves.front().z;
    for (const auto &move : path.moves) {
        const Point off = move.to - at;
        const double across = move.sweep != 0 ? std::abs(move.sweep) * std::hypot(at.x - move.centre.x, at.y - move.centre.y) : std::hypot(off.x, off.y);
        const double length = std::hypot(across, move.z - z);
        minutes += length / (move.motion == Motion::rapid ? std::max(limits.feed_xy.value_or(0), *numbers.feed) : feed_of(move, z, numbers));
        at = move.to;
        z = move.z;
    }
    return minutes * 60;
}

Numbers numbers_of(const Shop &shop, const Operation &operation, const Bit &bit) {
    const auto preset = operation.settings.find("preset");
    const auto *chosen = preset == operation.settings.end() ? nullptr : preset->second.as<std::string>();
    return numbers(bit, shop.material.id, chosen ? *chosen : std::string(), typed_in(operation.settings), shop.limits);
}

// trace: R-CAM-010.C3
std::string depth_problem(const Shop &shop, const Bit &bit, const Numbers &numbers) {
    if (!numbers.depth)
        return shop.material.id.empty() ? "Choose the material, or type how deep the bit goes at once."
                                        : "Nobody published how deep this bit goes at once in " + word_for(MATERIALS, shop.material.id) + ". Type the depth per pass.";
    return *numbers.depth > bit.mm(bit.cutting_length) + 1e-6 ? deep_text(bit, shop.model.units) : std::string();
}

bool matters(const Floor &floor, const Unreached &one) {
    const auto found = floor.room.nearest(one.at);
    const auto &ring = floor.room.rings()[found.ring];
    if (one.corner && ring[found.piece].source == OPEN)
        return false;
    // Between a wall and the end of the run out there is only air.
    const auto open = [&](const Ring &each) { return std::ranges::any_of(each, [&](const Piece &piece) { return piece.source == OPEN && nearest_on(piece, one.at).distance < one.width / 2 + 0.01; }); };
    if (!one.corner && std::ranges::any_of(floor.room.rings(), open))
        return false;
    if (floor.along.empty())
        return true;
    return std::ranges::any_of(floor.along, [&](const auto &wanted) {
        const auto &wall = floor.room.rings()[wanted.first];
        return std::ranges::any_of(wall, [&](const Piece &piece) { return nearest_on(piece, one.at).distance < one.width / 2 + 0.01; });
    });
}

void warn(Toolpath &result, std::string text) {
    if (std::ranges::find(result.warnings, text) == result.warnings.end())
        result.warnings.push_back(std::move(text));
}

bool take_path(Toolpath &result, const Shop &shop, const std::shared_ptr<const Path> &path) {
    result.stopped = result.stopped || path->stopped;
    if (path->stopped || !path->problem.empty())
        return false;
    result.layers = std::max(result.layers, path->layers);
    if (const auto time = time_of(*path, result.numbers, shop.limits))
        result.seconds = result.seconds.value_or(0) + *time;
    result.paths.push_back(path);
    return true;
}

} // namespace core::cam
