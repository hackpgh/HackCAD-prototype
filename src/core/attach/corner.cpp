#include "core/attach/corner.h"

#include "core/naming/reference.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::attach {
namespace {

/** A corner further than this from where it was asked for is not that corner, in mm. */
constexpr double CORNER_REACH = 0.01;

} // namespace

double distance(const kernel::Vec3 &a, const kernel::Vec3 &b) { return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z); }

std::optional<std::uint32_t> found_one(const Body &body, kernel::Part part, const PartName &name) {
    const auto outcome = body.find(part, name);
    if (outcome.state != naming::Outcome::State::found || outcome.numbers.size() != 1)
        return {};
    return outcome.numbers.front();
}

std::optional<std::uint32_t> corner_at(const kernel::Shape &shape, const kernel::Anatomy &anatomy, const kernel::Vec3 &at) {
    std::vector<std::uint32_t> all(anatomy.corners.size());
    for (std::size_t i = 0; i < all.size(); ++i)
        all[i] = static_cast<std::uint32_t>(i + 1);
    const auto places = kernel::looks(shape, kernel::Part::corner, all);
    if (!places)
        return {};
    std::optional<std::uint32_t> best;
    double closest = CORNER_REACH;
    for (std::size_t i = 0; i < all.size(); ++i)
        if (const double d = distance((*places)[i].centre, at); d <= closest) {
            closest = d;
            best = all[i];
        }
    return best;
}

std::optional<std::uint32_t> end_of(const kernel::Shape &shape, const kernel::Anatomy &anatomy, std::uint32_t edge,
                                    const kernel::Vec3 &at) {
    if (edge < 1 || edge > anatomy.edges.size())
        return {};
    const auto &ends = anatomy.edges[edge - 1];
    const auto places = kernel::looks(shape, kernel::Part::corner, {ends.from, ends.to});
    if (!places)
        return {};
    return distance((*places)[0].centre, at) <= distance((*places)[1].centre, at) ? ends.from : ends.to;
}

std::vector<PartName> edges_at(const Body &body, const kernel::Anatomy &anatomy, std::uint32_t corner, const std::string &feature,
                               std::size_t most) {
    std::vector<PartName> names;
    for (std::size_t e = 0; e < anatomy.edges.size() && names.size() < most; ++e) {
        const auto &edge = anatomy.edges[e];
        if (edge.tip || (edge.from != corner && edge.to != corner))
            continue;
        if (auto name = body.name_of(kernel::Part::edge, static_cast<std::uint32_t>(e + 1), feature))
            names.push_back(std::move(*name));
    }
    return names;
}

} // namespace core::attach
