#include "core/attach/offers.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace core::attach {
namespace {

constexpr double NARROWEST = 3;          // mm
constexpr double LONGEST_TO_WIDE = 8;    // of a body made here
constexpr double STEEPEST = 80;          // degrees from straight on

double dot(const kernel::Vec3 &a, const kernel::Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

/** The Top, Front and Right planes through a point, the one that faces the viewer most first. */
std::vector<Offer> planes_through(const kernel::Vec3 &at, const kernel::Vec3 &viewer) {
    std::vector<Offer> result;
    for (const char *name : {"top", "front", "right"}) {
        // To the thousandth of a millimetre, as the point comes from a mouse and the mesh on the screen.
        const double offset = std::round(dot(at, origin_plane(name).normal) * 1000) / 1000 + 0.0;
        result.push_back({"plane", {{"plane", {std::string(name)}}, {"offset", {offset}}}, {}, origin_plane(name, offset)});
    }
    std::stable_sort(result.begin(), result.end(), [&](const Offer &a, const Offer &b) {
        return std::abs(dot(a.plane.normal, viewer)) > std::abs(dot(b.plane.normal, viewer)) + 1e-9;
    });
    return result;
}

} // namespace

const char *name_of(Fit fit) {
    switch (fit) {
    case Fit::narrow: return "narrow";
    case Fit::turned_away: return "turned away";
    case Fit::curved: return "curved";
    case Fit::suitable: break;
    }
    return "suitable";
}

Fit fit_of(const kernel::FlatFace &face, Made made, const kernel::Vec3 &viewer) {
    const double smaller = std::min(face.width, face.height), large = std::max(face.width, face.height);
    if (smaller < NARROWEST || (made == Made::here && smaller * LONGEST_TO_WIDE < large))
        return Fit::narrow;
    const double length = std::sqrt(dot(viewer, viewer));
    const double steepest = std::cos(STEEPEST * std::numbers::pi / 180);
    if (length > 0 && dot(face.plane.normal, viewer) / length < steepest - 1e-9)
        return Fit::turned_away;
    return Fit::suitable;
}

kernel::Result<Offers> offers(const kernel::Shape &shape, std::uint32_t face, const FaceName &name, Made made,
                              const kernel::Vec3 &at, const kernel::Vec3 &viewer) {
    const auto measures = kernel::measure_face(shape, face);
    if (!measures)
        return measures.failure();
    if (measures->flat) {
        const auto flat = kernel::flat_face(shape, face);
        if (!flat)
            return flat.failure();
        Offers result{fit_of(*flat, made, viewer), {}};
        if (result.fit != Fit::suitable)
            result.list = planes_through(at, viewer);
        result.list.push_back({"face", {{"face", to_json(name)}}, {}, flat->plane});
        return result;
    }
    const auto tangent = kernel::tangent_plane(shape, face, at);
    if (!tangent)
        return tangent.failure();
    const json::Object touching{{"face", to_json(name)}, {"at", to_json(tangent->origin)}};
    Offers result{Fit::curved, {{"tangent", touching, {}, *tangent}, {"projected", touching, name, *tangent}}};
    for (auto &plane : planes_through(at, viewer))
        result.list.push_back(std::move(plane));
    return result;
}

} // namespace core::attach
