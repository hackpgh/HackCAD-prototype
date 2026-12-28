#include "core/assembly/build_order.h"
#include "core/plans/drawings.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace plans {
namespace {

using assembly::add;
using assembly::cross;
using assembly::dot;

constexpr double LIST = 66;                 ///< The width of the list of names (mm).
constexpr double ROW = 4.6, LETTERS = 3;    ///< Of the list.
constexpr double RING = 3.4, NEXT_RING = 8; ///< The radius of a ring, and from one to the next.
constexpr std::size_t TRIED = 40;           ///< Triangles of a part that are tried as the place of its number.

/** A part where it stands in the picture, seen along the eye. */
struct Standing {
    std::string name;
    std::vector<std::array<Vec3, 3>> triangles; ///< x to the right, y up, z towards the eye.
};

/** How near the eye a triangle is at a place; nothing beside it. */
std::optional<double> depth_at(const std::array<Vec3, 3> &t, double x, double y) {
    const double area = (t[1].x - t[0].x) * (t[2].y - t[0].y) - (t[2].x - t[0].x) * (t[1].y - t[0].y);
    if (std::abs(area) < 1e-9)
        return std::nullopt;
    const double b = ((x - t[0].x) * (t[2].y - t[0].y) - (t[2].x - t[0].x) * (y - t[0].y)) / area;
    const double c = ((t[1].x - t[0].x) * (y - t[0].y) - (x - t[0].x) * (t[1].y - t[0].y)) / area;
    if (b < 0 || c < 0 || b + c > 1)
        return std::nullopt;
    return t[0].z + b * (t[1].z - t[0].z) + c * (t[2].z - t[0].z);
}

double area_of(const std::array<Vec3, 3> &t) { return std::abs((t[1].x - t[0].x) * (t[2].y - t[0].y) - (t[2].x - t[0].x) * (t[1].y - t[0].y)); }

/** A place on a part that no other part hides; the middle of its largest triangle when all of them are hidden. */
Point2 place_on(const std::vector<Standing> &all, std::size_t which) {
    auto own = all[which].triangles;
    if (own.empty())
        return {};
    std::ranges::stable_sort(own, [](const auto &a, const auto &b) { return area_of(a) > area_of(b) + 1e-6; });
    const auto middle = [](const std::array<Vec3, 3> &t) { return Vec3{(t[0].x + t[1].x + t[2].x) / 3, (t[0].y + t[1].y + t[2].y) / 3, (t[0].z + t[1].z + t[2].z) / 3}; };
    for (std::size_t i = 0; i < std::min(TRIED, own.size()); ++i) {
        const auto at = middle(own[i]);
        const bool hidden = std::ranges::any_of(all, [&](const Standing &one) {
            return std::ranges::any_of(one.triangles, [&](const auto &t) {
                const auto depth = depth_at(t, at.x, at.y);
                return depth && *depth > at.z + 0.01;
            });
        });
        if (!hidden)
            return {at.x, at.y};
    }
    const auto at = middle(own.front());
    return {at.x, at.y};
}

struct Balloon {
    std::size_t number;
    Point2 on;    ///< The part, on paper.
    Point2 ring;  ///< The middle of the ring.
};

/** Puts rings one above the other at a side, each as near to the height of its part as the others allow. */
void spread(std::vector<Balloon> &side, double x, double low, double high) {
    std::ranges::stable_sort(side, [](const Balloon &a, const Balloon &b) { return a.on.y < b.on.y; });
    double least = low + RING;
    for (auto &one : side) {
        one.ring = {x, std::max(one.on.y, least)};
        least = one.ring.y + NEXT_RING;
    }
    double most = high - RING;
    for (auto one = side.rbegin(); one != side.rend(); ++one) {
        one->ring.y = std::min(one->ring.y, most);
        most = one->ring.y - NEXT_RING;
    }
}

} // namespace

std::optional<Drawing> exploded(const Work &work) {
    const auto order = assembly::order_of(work.scene, work.model, work.stop);
    if (!order)
        return std::nullopt;
    Drawing result{.page = Page("Exploded", *core::drawing::paper_of(work.size, false))};
    result.page.say({"The numbers follow the order in which the parts are put together."});
    const auto look = *core::drawing::look_of("iso");
    const auto up = cross(look.right, look.direction);
    Seen seen;
    std::vector<Standing> all;
    for (const auto &added : *order) {
        const auto *item = work.scene.item(added.body);
        if (!item || item->process == "ref" || !seen.add(item->solid->shape, key_of(work, *item), kernel::shifted(added.offset)))
            continue;
        Standing one{.name = item->name, .triangles = {}};
        for (const auto &triangle : item->mesh->triangles) {
            std::array<Vec3, 3> corners;
            for (std::size_t i = 0; i < 3; ++i) {
                const auto at = add(item->mesh->points[triangle.points[i]].position, added.offset);
                corners[i] = {dot(at, look.right), dot(at, up), -dot(at, look.direction)};
            }
            one.triangles.push_back(corners);
        }
        all.push_back(std::move(one));
        if (work.stop())
            return std::nullopt;
    }
    if (all.empty())
        return result;
    const auto area = result.page.area();
    Point2 low{1e300, 1e300}, high{-1e300, -1e300}; // of what is seen, which is less than the box of the box
    for (const auto &one : all)
        for (const auto &triangle : one.triangles)
            for (const auto &at : triangle) {
                low = {std::min(low.x, at.x), std::min(low.y, at.y)};
                high = {std::max(high.x, at.x), std::max(high.y, at.y)};
            }
    const double beside = 4 * RING + 4;
    const Point2 room{area.width - LIST - 2 * beside, area.height - 8};
    result.scale = scale_that_fits({high.x - low.x, high.y - low.y}, room, work.model.units);
    const Point2 middle{area.x + beside + room.x / 2, area.y + area.height / 2};
    // draw() puts the middle of the box around the box there, so its place is moved by how far the two middles are apart
    const auto [box_low, box_high] = core::drawing::seen_box(look, seen.low, seen.high);
    const Point2 off{((box_low.x + box_high.x) - (low.x + high.x)) / 2 * result.scale, ((box_low.y + box_high.y) - (low.y + high.y)) / 2 * result.scale};
    const auto view = draw(result.page, seen, "iso", {middle.x + off.x, middle.y + off.y}, result.scale, false);
    if (!view) {
        result.page.text(middle, "The lines of this drawing could not be computed.", 4, "middle");
        return result;
    }
    std::vector<Balloon> left, right;
    const auto fits = static_cast<std::size_t>((area.height - 2 * RING) / NEXT_RING);
    for (std::size_t i = 0; i < all.size() && i < 2 * fits; ++i) {
        const auto on = view->paper.at(place_on(all, i));
        const bool to_left = left.size() < fits && (on.x < middle.x || right.size() >= fits);
        (to_left ? left : right).push_back({.number = i + 1, .on = on, .ring = {}});
        if (work.stop())
            return std::nullopt;
    }
    spread(left, area.x + RING + 2, area.y, area.y + area.height);
    spread(right, area.x + area.width - LIST - RING - 2, area.y, area.y + area.height);
    for (const auto *side : {&left, &right})
        for (const auto &one : *side) {
            const double away = std::hypot(one.on.x - one.ring.x, one.on.y - one.ring.y), share = away > 0 ? RING / away : 0;
            result.page.line({one.ring.x + (one.on.x - one.ring.x) * share, one.ring.y + (one.on.y - one.ring.y) * share}, one.on);
            result.page.ring(one.ring, RING, std::to_string(one.number));
        }
    const auto rows = static_cast<std::size_t>((area.height - 4) / ROW);
    const double x = area.x + area.width - LIST + 4;
    double y = area.y + area.height - ROW;
    for (std::size_t i = 0; i < all.size(); ++i, y -= ROW) {
        if (i + 1 == rows && all.size() > rows) {
            result.page.text({x, y}, "and " + std::to_string(all.size() - i) + " more", LETTERS);
            break;
        }
        result.page.text({x, y}, shortened(std::to_string(i + 1) + "  " + all[i].name, LIST - 6, LETTERS), LETTERS);
    }
    return result;
}

} // namespace plans
