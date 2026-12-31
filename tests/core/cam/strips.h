// A part whose top is several strips, for what is left when some of them are cleared (R-CAM-040).
#pragma once

#include "core/cam/remaining.h"
#include "one_cut.h"
#include "setups.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace cam_work {

/** 60 by 40 by 10 mm with grooves across it, so that its top is as many strips, 3 mm below the top of the blank and 2 mm above its underside. */
struct Strips : Several {
    explicit Strips(int count, Lies lies = {.margin = 2, .above = 3, .under = 2}, double lower = 0) : Several(grooved(count, lower), lies) {}

    static std::vector<std::string> grooved(int count, double lower) {
        std::vector<std::pair<std::vector<core::cutting::Point>, double>> grooves;
        for (int i = 1; i < count; ++i)
            grooves.push_back({box(60.0 * i / count - 2, -1, 60.0 * i / count + 2, 41), -1});
        if (lower > 0)
            grooves.push_back({box(-1, -1, 28, 41), -lower});
        return shaped(60, 40, 10, grooves);
    }

    /** One of the strips, from the left. */
    json::Array strip(int number) const {
        std::vector<std::pair<double, std::uint32_t>> all;
        for (std::uint32_t face = 1; face <= piece->faces.size(); ++face)
            if (const auto room = piece->facing(face) == 1 ? cam::pocket_room(*piece, {.faces = {face}, .edges = {}}, 3, {}) : cam::Room{}; !room.floors.empty()) {
                const auto &where = room.floors[0].middles.at(0);
                if (std::abs(where.x - middle().x) > 0 || number >= 0)
                    all.emplace_back(where.x, face);
            }
        std::erase_if(all, [&](const auto &one) { return std::abs(piece->heights(one.second).first - (piece->top - 1)) < 0.01; }); // the grooves
        std::ranges::sort(all);
        const auto wanted = all.at(static_cast<std::size_t>(number)).second;
        return faces([&](std::uint32_t face) { return face == wanted; });
    }
    cam::Operation &clear(int number, const std::string &name) {
        auto &one = add("pocket", strip(number), flat(6));
        one.name = name;
        return one;
    }

    cam::Remaining left() const { return cam::remaining(*document().snapshot(), work, whole(), work.setups[at]); }
    double thick() const { return left().blank.size().z; }
    std::vector<std::string> notes() const { return cam::notes_of(*document().snapshot(), work, whole(), work.setups[at]); }
};

} // namespace cam_work
