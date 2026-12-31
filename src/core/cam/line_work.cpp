#include "core/cam/choice.h"
#include "core/cam/v_cut.h"
#include "core/cam/work_parts.h"
#include "core/kernel/bores.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Piece;
using cutting::Point;

/** What stays under every cut of a pointed bit, in mm (R-CAM-014 C5). */
constexpr double LEFT = 1;
/** How far beside an edge the part is looked at, in mm. */
constexpr double BESIDE = 0.01;

/** Whether a shape begins at the top of the part: beside each of its edges is material, right up to there. */
bool begins_at_top(const Workpiece &piece, const Space &shape) {
    std::vector<kernel::Vec3> points;
    for (const auto &ring : shape.rings())
        for (const auto &one : ring)
            for (const double part : {0.25, 0.5, 0.75}) {
                const Point along = cutting::unit(cutting::heading(one, part));
                const Point out = cutting::at(one, part) + Point{along.y, -along.x} * BESIDE;
                points.push_back(piece.frame.in_model({out.x, out.y, piece.top - BESIDE}));
            }
    const auto found = kernel::filled(piece.body->shape(), points);
    return found && std::ranges::all_of(*found, [](bool one) { return one; });
}

} // namespace

double engraved_depth(const Bit &bit, double line) {
    return std::max(SCRATCH, Cone{.angle = *bit.angle, .tip = bit.mm(bit.tip_width.value_or(0)) / 2, .radius = bit.width() / 2}.depth_for(line));
}

bool is_line_work(const std::string &type) { return type == "engrave" || type == "v_carve"; }

// trace: R-CAM-014.C2, R-CAM-014.C3, R-CAM-014.C5, R-CAM-014.C7, R-CAM-014.C8
void cut_lines(const Shop &shop, const Operation &operation, const Workpiece &piece, const Chosen &chosen, const Bit &bit, Toolpath &result) {
    const auto length = [&](double mm) { return stock::length_text(std::round(mm * 1000) / 1000, shop.model.units); };
    const auto fail = [&](std::string problem) { result.problem = std::move(problem); };
    if (bit.type != "v_bit")
        return fail("Only a V-bit can cut this. " + bit.name + " is a " + word_for(BIT_TYPES, bit.type) + " bit.");
    if (!bit.angle || *bit.angle <= 0 || *bit.angle >= 180)
        return fail("Nobody said what angle this bit has. Type it in the tool library.");
    const bool carves = operation.type == "v_carve";
    if (chosen.faces.empty())
        return fail("Choose the floor of the engraved shape.");
    auto room = pocket_room(piece, {.faces = chosen.faces, .edges = {}}, 0, carves ? number_in(operation.settings, "depth") : std::nullopt);
    if (!room.problem.empty())
        return fail(std::move(room.problem));
    result.numbers = numbers_of(shop, operation, bit);
    if (auto problem = depth_problem(shop, bit, result.numbers); !problem.empty())
        return fail(std::move(problem));
    if (!bit.tip_width)
        warn(result, "Nobody said how wide the tip of this bit is, so it counts as sharp. With a blunt tip the lines get wider than drawn.");

    const Cone cone{.angle = *bit.angle, .tip = bit.mm(bit.tip_width.value_or(0)) / 2, .radius = bit.width() / 2, .centre_cutting = bit.centre_cutting};
    // Never deeper than the bit cuts, and never through the work.
    const double most = std::max(piece.blank_top - bit.mm(bit.cutting_length), std::max(piece.blank_bottom, piece.bottom) + LEFT);
    if (most > piece.top - SCRATCH)
        return fail("This bit cuts " + length(bit.mm(bit.cutting_length)) + " deep and does not get down to the top of the part. Use a longer one, or take off what is above the part first.");
    for (const auto &floor : room.floors) {
        if (std::ranges::any_of(floor.room.rings(), [](const Ring &ring) { return std::ranges::any_of(ring, [](const Piece &one) { return one.source == OPEN; }); }))
            return fail("This shape runs out over the side of the part. A pointed bit needs an edge on every side of it.");
        if (!begins_at_top(piece, floor.room))
            return fail("This shape has to begin at the top of the part and go straight down from there.");
        const auto shape = sorted(floor.room);
        Carving carving{.top = piece.blank_top, .surface = piece.top, .deepest = most, .per_pass = *result.numbers.depth};
        double line = 0;
        if (carves)
            carving.deepest = std::max(most, floor.z);
        else {
            line = number_in(operation.need, "line").value_or(line_width(shape).value_or(0));
            if (piece.top - cone.depth_for(line) < std::max(most, piece.top - (cone.radius - cone.tip) / cone.slope()) - 1e-6)
                return fail("Lines " + length(line) + " wide are too wide for this bit. Use a wider one or one with a flatter tip, or cut them as a pocket.");
            if (const double down = engraved_depth(bit, line); down > piece.top - floor.z + 0.01)
                warn(result, "For lines " + length(line) + " wide this bit goes " + length(down) + " into the part. The model has them only " + length(piece.top - floor.z) + " deep.");
        }
        eval::Hasher hash;
        add(hash.add(operation.type), shape.rings());
        for (const double value : {cone.angle, cone.tip, cone.radius, cone.centre_cutting ? 1.0 : 0.0, carving.top, carving.surface, carving.deepest, carving.per_pass, line})
            hash.add(rounded(value));
        const auto path = shop.store.get(hash.key(), [&] { return carves ? v_carve(shape, cone, carving, shop.stop) : engrave(shape, cone, carving, line, shop.stop); });
        if (!path->problem.empty())
            return fail("No safe path. " + path->problem);
        if (!take_path(result, shop, path))
            return;
        double deepest = piece.top;
        for (const auto &move : path->moves)
            deepest = std::min(deepest, move.z);
        if (path->flat)
            warn(result, "Where this shape is wider than " + length(cone.width_at(piece.top - deepest)) + ", the bit cannot touch both edges. The floor is flat there, " + length(piece.top - deepest) + " into the part.");
        for (const auto &one : path->thin) {
            const auto drawn = length(one.width), tip = length(2 * cone.tip);
            warn(result, carves ? "A place " + drawn + " wide is narrower than the tip of this bit, " + tip + ". It is not cut."
                                : "A line will be wider than drawn: " + tip + " instead of " + drawn + ", for the tip of this bit is that wide.");
            result.unreached.push_back(one);
        }
        result.floors.push_back(deepest);
        result.wanted.push_back({.kind = Wanted::Kind::lines, .z = deepest, .rings = shape.rings(), .surface = piece.top});
        result.depth = std::max(result.depth, piece.blank_top - deepest);
    }
}

} // namespace core::cam
