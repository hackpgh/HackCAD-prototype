// Free movements that go together (R-MOT-001): what a ratio adds to the equations, and how far a drive gets with all that it carries.
#include "core/assembly/solver_system.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace assembly::solver {

std::vector<Carried> carried_by(const Assembly &assembly, const Way &way) {
    std::vector<Carried> all{{way}};
    for (std::size_t i = 0; i < all.size(); ++i)
        for (const auto &ratio : assembly.ratios) {
            const auto from = all[i];
            const auto add = [&](const Way &next, double per, double offset) {
                if (std::ranges::find(all, next, &Carried::way) == all.end())
                    all.push_back({next, per, offset});
            };
            if (ratio.driver == from.way)
                add(ratio.driven, from.per * ratio.per, from.offset * ratio.per + ratio.offset);
            if (ratio.driven == from.way)
                add(ratio.driver, from.per / ratio.per, (from.offset - ratio.offset) / ratio.per);
        }
    return all;
}

namespace detail {

double System::per(const Ratio &ratio) const {
    const auto as_mm = [&](const Way &way) { return unit(way.link, way.freedom) * scale(way.link, way.freedom); };
    return ratio.per * as_mm(ratio.driven) / as_mm(ratio.driver);
}

double System::weight(const Ratio &ratio) const { return std::max(1.0, std::abs(per(ratio))); }

double System::off(const Ratio &ratio) const {
    const auto &[link, freedom] = ratio.driven;
    return (value(ratio.driven) - ratio.per * value(ratio.driver) - ratio.offset) * unit(link, freedom) * scale(link, freedom) / weight(ratio);
}

Row System::row_of(const Ratio &ratio) const {
    Row row{.entries = {}, .wanted = -off(ratio)};
    const auto add = [&](const Way &way, double by) {
        for (const auto &[column, entry] : row_of(way.link, way.freedom).entries)
            row.entries.emplace_back(column, entry * by);
    };
    add(ratio.driven, 1 / weight(ratio));
    add(ratio.driver, -per(ratio) / weight(ratio));
    return row;
}

System::Aim System::aim(const Drive &drive) const {
    Aim aim{drive.value};
    const double from = value(drive);
    for (const auto &[way, per, offset] : carried_by(assembly_, {drive.link, drive.freedom})) {
        const auto &range = assembly_.links[way.link].ranges[way.freedom];
        for (const bool highest : {false, true}) {
            const double limit = highest ? range.highest : range.lowest;
            if (!std::isfinite(limit))
                continue;
            const double end = (limit - offset) / per;
            // An upper limit of what goes the other way is a lower one of the drive.
            const bool above = highest == (per > 0);
            if (above ? aim.value > end : aim.value < end) {
                aim.value = std::abs(end - from) < 1e-9 ? from : end; // at its limit already, but for a rounding
                aim.stop = Stop{way, highest};
            }
        }
    }
    return aim;
}

std::optional<Stop> System::end(const std::vector<Drive> &drives) const {
    for (const auto &one : drives)
        if (auto found = aim(one).stop)
            return found;
    return std::nullopt;
}

double System::longest(const Drive &drive) const {
    double most = 1e9;
    for (const auto &[way, per, offset] : carried_by(assembly_, {drive.link, drive.freedom})) {
        const auto start = first_free_[way.link];
        if (start == NONE || in_loop_[start + way.freedom])
            most = std::min(most, LARGEST_TURN * size_ / (unit(way.link, way.freedom) * scale(way.link, way.freedom)) / std::abs(per));
    }
    return most;
}

} // namespace detail
} // namespace assembly::solver
