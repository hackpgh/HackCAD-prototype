#include "core/features/extrude.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>
#include <string>
#include <string_view>
#include <vector>

namespace features {
namespace {

kernel::Vec3 times(const kernel::Vec3 &v, double by) { return {v.x * by, v.y * by, v.z * by}; }

kernel::Vec3 plus(const kernel::Vec3 &a, const kernel::Vec3 &b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }

/** The unit normal of a plane; the kernel refuses one of length 0. */
kernel::Vec3 unit(const kernel::Vec3 &v) {
    const double length = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    return length > 0 ? times(v, 1 / length) : v;
}

/** The profile at `from` along `way`. */
kernel::Profile moved(kernel::Profile profile, const kernel::Vec3 &way, double from) {
    profile.plane.origin = plus(profile.plane.origin, times(way, from));
    return profile;
}

/** One part of an extrude: from `from` along `way`, `length` long, its sides tapered from where it starts. */
kernel::Result<kernel::Made> piece(const kernel::Profile &profile, const kernel::Vec3 &way, double from, double length,
                                   double taper) {
    return kernel::extrude_traced(moved(profile, way, from), way, length, taper);
}

/** Two parts joined that each start at the same place and go opposite ways: the caps between them are gone. */
kernel::Result<kernel::Made> both_ways(const kernel::Profile &profile, const kernel::Vec3 &way, double from, double ahead,
                                       double back, double taper) {
    const auto first = piece(profile, way, from, ahead, taper);
    if (!first)
        return first;
    const auto second = piece(profile, times(way, -1), -from, back, taper);
    if (!second)
        return second;
    const auto joined = kernel::combine_traced(kernel::Boolean::join, first->shape, second->shape);
    if (!joined)
        return joined;
    // What each face came from in the two parts, so that names() reads it as from one extrude; the start of the second
    // is the far end of the extrude, which is also called its start.
    kernel::Made made{joined->shape, {}};
    for (const auto &face : joined->faces) {
        auto &from = made.faces.emplace_back();
        for (const auto &one : face) {
            const auto &parts = one.operand == 0 ? first->faces : second->faces;
            if (one.number >= 1 && one.number <= parts.size())
                for (auto was : parts[one.number - 1]) {
                    if (one.operand == 1 && was.what == kernel::From::What::end)
                        was.what = kernel::From::What::start;
                    from.push_back(was);
                }
        }
        std::sort(from.begin(), from.end());
        from.erase(std::unique(from.begin(), from.end()), from.end());
    }
    return made;
}

} // namespace

kernel::Result<kernel::Made> evaluate(const ExtrudeInputs &inputs, const ExtrudeParams &params) {
    const auto &profile = inputs.profile;
    const auto way = times(unit(profile.plane.normal), params.reverse ? -1 : 1);
    switch (params.direction) {
    case Direction::one_side: return piece(profile, way, params.offset, params.distance, params.taper);
    case Direction::symmetric:
        if (std::abs(params.taper) <= 1e-9)
            return piece(profile, way, params.offset - params.distance / 2, params.distance, 0);
        return both_ways(profile, way, params.offset, params.distance / 2, params.distance / 2, params.taper);
    case Direction::two_distances:
        if (std::abs(params.taper) <= 1e-9)
            return piece(profile, way, params.offset - params.distance2, params.distance + params.distance2, 0);
        return both_ways(profile, way, params.offset, params.distance, params.distance2, params.taper);
    }
    return kernel::Failure{kernel::Error::bad_input, "There is no such direction."};
}

naming::FaceNames names(const kernel::Made &made, std::string_view step, const std::string &region,
                        const std::vector<std::vector<std::string>> &pieces) {
    using What = kernel::From::What;
    return naming::follow(made.faces, {}, [&](const kernel::From &from) -> std::string {
        const auto own = std::string(step) + "/";
        if (from.what == What::start || from.what == What::end)
            return own + region + (from.what == What::start ? "/start" : "/end");
        if (from.what == What::piece && from.operand < pieces.size() && from.number < pieces[from.operand].size())
            return own + pieces[from.operand][from.number] + "/side";
        return {};
    });
}

kernel::Result<Named> extrude(const std::vector<Region> &regions, const ExtrudeParams &params, std::string_view step) {
    if (regions.empty())
        return kernel::Failure{kernel::Error::bad_input, "It has no region to extrude."};
    std::optional<Named> all;
    for (const auto &region : regions) {
        const auto made = evaluate({region.profile}, params);
        if (!made)
            return made.failure();
        Named one{made->shape, names(*made, step, region.name, region.pieces)};
        if (!all) {
            all = std::move(one);
            continue;
        }
        const auto joined = kernel::combine_traced(kernel::Boolean::join, all->shape, one.shape);
        if (!joined)
            return joined.failure();
        all = Named{joined->shape, naming::follow(joined->faces, {&all->faces, &one.faces})};
    }
    return *all;
}

} // namespace features
