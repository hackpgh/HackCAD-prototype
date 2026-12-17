/**
 * @file
 * How much of its sides a corner takes (R-SKT-036): within the corners' files only.
 */
#pragma once

#include "core/sketch/corners.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace sketch {

/** Whether everything a shape names is there, so that it can be built. */
bool corners_whole(const Sketch &sketch, const Corners &shape);

/** A line of a shape between its corners. */
struct CornerSide {
    std::string line;
    std::optional<std::size_t> from = {}, to = {}; ///< The corners at its start and at its end on the way round, when they are corners.
    double length = 0;                             ///< From corner point to corner point, or to its end that is no corner.
};

/** The sides of a shape and the angles at its corners. */
struct Room {
    std::vector<CornerSide> sides;
    std::vector<Vec> in, out;     ///< Of each corner: the way from its point along the line before it and the one after it.
    std::vector<double> half_tan; ///< Of each corner: tan of half the angle between its lines.

    Room(const Sketch &sketch, const Corners &shape) {
        const auto away = [&](const Ref &end) {
            const Ref opposite{end.entity, end.spot == Spot::start ? Spot::end : Spot::start};
            return unit(vec(*position(sketch, opposite)) - vec(*position(sketch, end)));
        };
        for (const auto &corner : shape.corners) {
            in.push_back(away(corner.in));
            out.push_back(away(corner.out));
            const double angle = std::acos(std::clamp(dot(in.back(), out.back()), -1.0, 1.0));
            half_tan.push_back(std::tan(angle / 2));
        }
        const auto side_of = [&](const std::string &line) -> CornerSide & {
            const auto found = std::find_if(sides.begin(), sides.end(), [&](const CornerSide &side) { return side.line == line; });
            if (found != sides.end())
                return *found;
            sides.push_back({line});
            return sides.back();
        };
        for (std::size_t i = 0; i < shape.corners.size(); ++i) {
            side_of(shape.corners[i].out.entity).from = i;
            side_of(shape.corners[i].in.entity).to = i;
        }
        for (auto &side : sides) {
            if (side.from && side.to) {
                side.length = length(corner_place(sketch, shape.corners[*side.to]) - corner_place(sketch, shape.corners[*side.from]));
            } else {
                const auto &corner = shape.corners[side.from ? *side.from : *side.to];
                const auto &end = side.from ? corner.out : corner.in;
                const Ref opposite{end.entity, end.spot == Spot::start ? Spot::end : Spot::start};
                side.length = length(vec(*position(sketch, opposite)) - corner_place(sketch, corner));
            }
        }
    }

    /** How much of each of its lines a corner takes from its point. */
    double take(std::size_t corner, Finish finish, double size) const {
        switch (finish) {
        case Finish::round:
            return half_tan[corner] > 0 ? size / half_tan[corner] : INFINITY;
        case Finish::chamfer:
            return size;
        case Finish::sharp:
            break;
        }
        return 0;
    }
};

} // namespace sketch
