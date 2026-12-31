#include "core/cam/turn.h"

#include "core/cam/hole_path.h"
#include "core/cam/order.h"
#include "core/cam/work_parts.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {

namespace {

/** The whole blank of a job, and which of its setups has an operation. */
struct Where {
    Box blank;
    std::size_t setup = 0;
};
std::optional<Where> where(const Shop &shop, const Operation &operation) {
    const auto found = std::ranges::find_if(shop.job.setups, [&](const Setup &setup) { return std::ranges::find(setup.operations, operation.id, &Operation::id) != setup.operations.end(); });
    if (found == shop.job.setups.end())
        return {};
    const auto placed = place(shop.model, shop.job.body, shop.job.blank);
    return placed.blank ? std::optional(Where{*placed.blank, static_cast<std::size_t>(found - shop.job.setups.begin())}) : std::nullopt;
}

double tip_of(const std::vector<Down> &places) { return std::ranges::min_element(places, {}, &Down::tip)->tip; }

} // namespace

double pin_hole_depth(const Workpiece &piece) { return piece.blank_top - piece.blank_bottom + PIN_BELOW; }

// trace: R-CAM-017.C4
void cut_pin_holes(const Shop &shop, const Operation &operation, const Workpiece &piece, const Bit &bit, Toolpath &result) {
    const auto units = shop.model.units;
    const auto length = [&](double mm) { return stock::length_text(mm, units); };
    const auto fail = [&](std::string problem) { result.problem = std::move(problem); };
    const auto at = where(shop, operation);
    const auto holes = at ? holes_in(shop.job, at->setup, at->blank) : std::vector<PinHole>{};
    if (holes.empty())
        return fail("No setup of this job has pins. Add a setup that turns the blank over.");
    if (at->setup != 0)
        return fail("Pin holes are drilled in the first setup, before the blank is turned. Move this operation there.");
    const double down = pin_hole_depth(piece), wide = holes.front().diameter, most = bit.mm(bit.cutting_length);
    if (down > most + 1e-6)
        return fail("This bit cuts " + length(most) + " deep, and it would go " + length(down) + " down from the top of the blank. Use a longer one.");
    std::vector<Down> places;
    for (const auto &hole : holes)
        places.push_back({.at = hole.at, .tip = piece.blank_top - down});
    places = in_turn(std::move(places));

    result.numbers = numbers_of(shop, operation, bit);
    warn(result, "The holes go " + length(PIN_BELOW) + " into the board under the blank. Put one there that is thicker than that.");
    eval::Hasher hash;
    hash.add("pins").add(rounded(piece.blank_top));
    for (const auto &one : places)
        hash.add(rounded(one.at.x)).add(rounded(one.at.y)).add(rounded(one.tip));
    std::shared_ptr<const Path> path;
    if (bit.type == "drill") {
        if (std::abs(difference_of(bit, wide)) > std::max(DRILL_DIFFERENCE, number_in(operation.settings, "acceptedDifference").value_or(0)) + 1e-6)
            return fail(difference_text(bit, wide, units) + " A pin would be loose or not go in. Choose the right drill, or pins of its width.");
        result.numbers = of_drill(result.numbers, bit, typed_in(operation.settings), shop.limits);
        const double peck = *result.numbers.depth;
        result.numbers.depth = std::min(peck, down);
        hash.add(rounded(peck));
        path = shop.store.get(hash.key(), [&] { return drill(places, piece.blank_top, peck, shop.stop); });
    } else if (bit.type == "flat") {
        if (auto problem = depth_problem(shop, bit, result.numbers); !problem.empty())
            return fail(std::move(problem));
        const double radius = bit.width() / 2, stepover = number_in(operation.settings, "stepover").value_or(USUAL_STEPOVER) / 100 * bit.width(), per_pass = *result.numbers.depth;
        if (wide / 2 - radius <= SPRING)
            return fail("This bit is " + length(bit.width()) + " wide and the pin hole " + length(wide) + ". Use a drill of that width, or a narrower flat bit.");
        const Cutter cutter{.radius = radius, .centre_cutting = bit.centre_cutting};
        add(hash, cutter, {.top = wide / 2, .floor = stepover, .per_pass = per_pass});
        path = shop.store.get(hash.key(), [&] { return bore(places, wide / 2, cutter, piece.blank_top, per_pass, stepover, shop.stop); });
    } else {
        return fail("Only a drill or a flat bit can make pin holes.");
    }
    if (!path->problem.empty())
        return fail("No safe path. " + path->problem);
    if (!take_path(result, shop, path))
        return;
    result.floors.push_back(tip_of(places));
    result.depth = down;
    for (const auto &one : places)
        result.wanted.push_back({.kind = Wanted::Kind::hole, .z = one.tip, .at = one.at, .radius = (bit.type == "drill" ? bit.width() : wide) / 2});
}

// trace: R-CAM-017.C2
std::string hits_pin(const Shop &shop, const Operation &operation, const Workpiece &piece, const Toolpath &path) {
    if (operation.type == "pin_holes" || std::ranges::all_of(shop.job.setups, [](const Setup &one) { return one.pins.empty(); }))
        return {};
    const auto at = where(shop, operation);
    const auto *tool = tool_in(shop.job, operation.tool);
    if (!at || !tool || !tool->bit)
        return {};
    const auto units = shop.model.units;
    const double thick = at->blank.size().z, width = tool->bit->width();
    // A pin is as long as its hole in the board and half the blank, and what holds the blank on it has to stay.
    const double lowest = piece.blank_bottom + pin_height(thick) + std::clamp(thick / 4, PIN_CLEAR, PIN_WALL);
    for (const auto &hole : holes_in(shop.job, at->setup, at->blank)) {
        const double keep = (hole.diameter + width) / 2 + PIN_CLEAR - 1e-6;
        for (const auto &one : path.paths) {
            cutting::Point from{};
            double z = piece.blank_top + CLEARANCE;
            for (const auto &move : one->moves) {
                if (move.motion != Motion::rapid && std::min(z, move.z) < lowest) {
                    const auto way = move.sweep == 0 ? cutting::line(from, move.to)
                                                     : cutting::arc(move.centre, std::hypot(from.x - move.centre.x, from.y - move.centre.y), std::atan2(from.y - move.centre.y, from.x - move.centre.x), move.sweep);
                    const bool still = std::hypot(from.x - move.to.x, from.y - move.to.y) < 1e-9 && move.sweep == 0;
                    if ((still ? std::hypot(from.x - hole.at.x, from.y - hole.at.y) : nearest_on(way, hole.at).distance) < keep) {
                        const double needed = margin_beside(hole.diameter, width, units);
                        const bool of_margin = shop.job.blank.kind == "margin" && is_outline(operation);
                        if (of_margin && shop.job.blank.margin >= needed - 1e-6)
                            return "The bit would hit " + hole.name + ". Put the pins in anew, then they stand nearer to the edge.";
                        return "The bit would hit " + hole.name + ". " +
                               (of_margin
                                    ? "Make the margin of the blank at least " + margin_text(needed, units) + " and put the pins in anew, or take a narrower bit."
                                    : "Move the pin, or take a narrower bit.");
                    }
                }
                from = move.to;
                z = move.z;
            }
        }
    }
    return {};
}

} // namespace core::cam
