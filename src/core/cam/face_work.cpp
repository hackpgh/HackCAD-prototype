#include "core/cam/choice.h"
#include "core/cam/feeds.h"
#include "core/cam/work_parts.h"
#include "core/cutting/sources.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Piece;
using cutting::Point;

/** How far the bit stays off a wall beside the face, in mm. */
constexpr double OFF_WALL = 0.5;

const std::string NOTHING = "The blank is no higher than this face, so there is nothing to take off. Give the blank more above the part.";

/** Some faces, seen from above. */
cutting::Box around(const Workpiece &piece, const std::vector<std::uint32_t> &faces) {
    cutting::Box box;
    std::set<std::string> engraved;
    for (const auto face : faces)
        if (const auto edges = kernel::face_edges(piece.body->shape(), face, piece.level(0)))
            for (const auto &one : cutting::face_pieces(*edges, engraved))
                box.add(cutting::box_of(one));
    return box.empty() ? piece.around : box;
}

} // namespace

std::vector<std::uint32_t> top_faces(const Workpiece &piece) {
    std::vector<std::uint32_t> result;
    for (std::uint32_t face = 1; face <= piece.faces.size(); ++face)
        if (piece.facing(face) == 1 && piece.heights(face).first > piece.top - 1e-3)
            result.push_back(face);
    return result;
}

Room face_room(const Workpiece &piece, const std::vector<std::uint32_t> &faces, double radius, std::optional<double> depth) {
    if (faces.empty())
        return {.problem = "The top of this part is not flat. Choose the flat face to cut."};
    if (std::ranges::any_of(faces, [&](std::uint32_t face) { return piece.facing(face) == 1 && piece.heights(face).first > piece.blank_top - 1e-3; }))
        return {.problem = NOTHING};
    const auto &block = piece.block;
    const auto seen = around(piece, faces);
    const double over = std::max({seen.low.x - block.low.x, seen.low.y - block.low.y, block.high.x - seen.high.x, block.high.y - seen.high.y, 0.0});
    return pocket_room(piece, {.faces = faces, .edges = {}}, 2 * radius + over + 1, depth);
}

// trace: R-CAM-015.C1, R-CAM-015.C2, R-CAM-015.C3, R-CAM-015.C4
void cut_face(const Shop &shop, const Operation &operation, const Workpiece &piece, const Chosen &chosen, const Bit &bit, Toolpath &result) {
    const auto length = [&](double mm) { return stock::length_text(mm, shop.model.units); };
    const auto fail = [&](std::string problem) { result.problem = std::move(problem); };
    if (bit.type != "flat" && bit.type != "surfacing")
        return fail("Only a flat or a surfacing bit can cut this. " + bit.name + " is a " + word_for(BIT_TYPES, bit.type) + " bit.");
    result.numbers = numbers_of(shop, operation, bit);
    if (auto problem = depth_problem(shop, bit, result.numbers); !problem.empty())
        return fail(std::move(problem));

    const double radius = bit.width() / 2;
    const auto &block = piece.block;
    auto room = face_room(piece, chosen.faces.empty() ? top_faces(piece) : chosen.faces, radius, number_in(operation.settings, "depth"));
    if (!room.problem.empty())
        return fail(std::move(room.problem));
    for (auto &text : room.warnings)
        warn(result, std::move(text));
    const auto air = [&](Point p) { return p.x <= block.low.x - radius || p.y <= block.low.y - radius || p.x >= block.high.x + radius || p.y >= block.high.y + radius; };

    for (const auto &floor : room.floors) {
        const double allowance = piece.blank_top - floor.z;
        if (allowance < 1e-6)
            return fail(NOTHING);
        if (allowance > bit.mm(bit.cutting_length) + 1e-6)
            return fail("This bit cuts " + length(bit.mm(bit.cutting_length)) + " deep, and it would go " + length(allowance) + " down from the top of the blank. Use a longer one.");
        double per_pass = *result.numbers.depth;
        if (const auto passes = number_in(operation.settings, "passes")) {
            const double each = allowance / std::max(1.0, *passes);
            if (each > per_pass + 1e-6)
                warn(result, "Each pass takes off " + length(each) + ". That is more than the " + length(per_pass) + " this bit goes down at once.");
            per_pass = each;
        }
        const bool open = std::ranges::all_of(floor.room.rings(), [](const Ring &ring) { return std::ranges::all_of(ring, [](const Piece &one) { return one.source == OPEN; }); });
        const auto free = open ? std::optional(floor.room.rings()) : sorted(floor.room).inset(OFF_WALL);
        if (!free)
            return fail("The way of the bit cannot be worked out for this shape.");
        const auto rings = sorted(Space(*free));
        if (free->empty() || rings.widest() < bit.width())
            return fail("No safe path. The bit does not fit between the walls here. Use a smaller bit.");

        const Cutter cutter{.radius = radius, .centre_cutting = bit.centre_cutting};
        const Depths deep{.top = piece.blank_top, .floor = floor.z, .per_pass = per_pass};
        const double stepover = std::min(90.0, number_in(operation.settings, "stepover").value_or(USUAL_STEPOVER)) / 100 * bit.width();
        eval::Hasher hash;
        add(hash.add("face"), rings.rings());
        add(hash, cutter, deep);
        for (const double value : {stepover, block.low.x, block.low.y, block.high.x, block.high.y})
            hash.add(rounded(value));
        const auto path = shop.store.get(hash.key(), [&] { return clear(rings, cutter, deep, stepover, shop.stop, air); });
        if (!path->problem.empty() || !path->no_way_down.empty())
            return fail("No safe path. The bit cannot get to all of this face from beside the blank. Use a smaller bit, or cut it as a pocket.");
        if (!open)
            warn(result, "The bit stays " + length(OFF_WALL) + " off the wall beside this face. A strip as wide is not cut there.");
        for (const auto &one : unreached(floor.room, radius))
            if (matters(floor, one))
                result.unreached.push_back(one);
        result.numbers.depth = per_pass;
        result.wanted.push_back({.kind = Wanted::Kind::room, .z = floor.z, .rings = rings.rings()});
        result.floors.push_back(floor.z);
        result.depth = std::max(result.depth, piece.blank_top - floor.z);
        if (!take_path(result, shop, path))
            return;
    }
}

} // namespace core::cam
