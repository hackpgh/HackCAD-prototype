#include "core/plans/drawings.h"
#include "core/stock/library.h"

#include <algorithm>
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
using assembly::unit;

constexpr double HEADING = 13, INSET = 4; ///< Above the drawings of a joint, and around them (mm).

/** The settings of a joint as a member reads them. */
std::string sizes_of(const features::joint::Layout &layout, core::Units units) {
    std::vector<std::string> all;
    const auto say = [&](const char *name, const std::optional<double> &value) {
        if (value && *value > 0)
            all.push_back(name + (" " + stock::length_text(*value, units)));
    };
    const auto &used = layout.used;
    say("depth", used.depth);
    say("length", used.length);
    say("thickness", used.thickness);
    say("shoulder", used.shoulder);
    say("diameter", used.diameter);
    say("screws", used.screw);
    if (used.fingers && *used.fingers > 0)
        all.push_back(std::to_string(std::lround(*used.fingers)) + " fingers");
    if (layout.fasteners > 0)
        all.push_back(std::to_string(layout.fasteners) + (used.diameter ? " dowels" : " screws"));
    auto text = joined(all);
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z')
        text[0] = static_cast<char>(text[0] - 'a' + 'A');
    return text;
}

/** One joint: along its width with what is hidden, and its parts pulled apart. */
bool show(Page &page, const Work &work, const Joinery &kind, const Rect &cell) {
    const auto &joint = work.scene.joints[kind.joint];
    const auto &where = joint.layout->where;
    const auto *first = work.scene.item(joint.first), *second = work.scene.item(joint.second);
    page.text({cell.x + INSET, cell.y + cell.height - 6}, shortened(features::joint::called(joint.kind) + " · " + first->name + " and " + second->name, cell.width - 2 * INSET, 3.5), 3.5,
              "left", true);
    page.text({cell.x + INSET, cell.y + cell.height - 11},
              shortened(sizes_of(*joint.layout, work.model.units) + (kind.count == 1 ? " · Used once" : " · Used " + std::to_string(kind.count) + " times"), cell.width - 2 * INSET, 3), 3);
    const double half = cell.width / 2;
    const double most = std::min(half / 2, (cell.height - HEADING) / 2) - INSET - 3; // of a ring on paper, with room for its scale below
    const double deep = std::max({where.thickness, joint.layout->longer, joint.layout->used.depth.value_or(0), joint.layout->used.length.value_or(0)});
    const auto detail = [&](const char *name, const kernel::Look &look, double radius, const kernel::Motion &motion, const Vec3 &around, double x, bool hidden) {
        Seen seen;
        if (!seen.add(first->solid->shape, key_of(work, *first)) || !seen.add(second->solid->shape, key_of(work, *second), motion))
            return false;
        const double scale = scale_that_fits({2 * radius, 2 * radius}, {2 * most, 2 * most}, work.model.units);
        const Point2 at{x, cell.y + INSET + 5 + (cell.height - HEADING - INSET - 5) / 2};
        if (!draw(page, seen, name, at, scale, hidden, {.look = look, .cut = {}, .whole = {}, .ring = core::drawing::Ring{.centre = core::drawing::seen_at(look, around), .radius = radius}}))
            return false;
        page.text({x, cell.y + 3}, "Scale " + core::drawing::scale_text(scale), 2.5, "middle");
        return true;
    };
    const double apart = deep * 1.6;
    const double wide = std::clamp(where.width * 0.6, 2.5 * deep, 6 * deep);
    const auto eye = unit(add(add({-where.n.x, -where.n.y, -where.n.z}, where.u, 0.9), where.v, -0.7));
    auto right = where.n; // the first part stands on the left, the second comes from the right
    if (std::abs(dot(eye, right)) > 0.95)
        right = where.u;
    right = unit(add(right, eye, -dot(eye, right)));
    const bool closed = detail("detail-1", {.direction = where.u, .right = where.n}, 1.8 * deep, {}, where.centre, cell.x + half / 2, true);
    return detail("detail-2", {.direction = eye, .right = right}, wide, kernel::shifted({where.n.x * apart, where.n.y * apart, where.n.z * apart}), add(where.centre, where.n, apart / 2),
                  cell.x + half * 1.5, false) &&
           closed;
}

} // namespace

std::vector<Joinery> kinds_of_joints(const assembly::Scene &scene) {
    std::vector<Joinery> result;
    for (std::size_t i = 0; i < scene.joints.size(); ++i) {
        const auto &joint = scene.joints[i];
        const auto *first = scene.item(joint.first), *second = scene.item(joint.second);
        if (!joint.layout || !first || !second || not_made(*first) || not_made(*second))
            continue;
        const auto same = std::ranges::find_if(result, [&](const Joinery &one) { return scene.joints[one.joint].kind == joint.kind; });
        if (same == result.end())
            result.push_back({.joint = i, .count = 1});
        else
            ++same->count;
    }
    return result;
}

Drawing joinery(const Work &work, const std::vector<Joinery> &kinds, std::size_t first) {
    Drawing result{.page = Page("Joinery details", *core::drawing::paper_of(work.size, false))};
    result.page.say({"Each kind of joint once: put together, seen along its width, and pulled apart."});
    const auto area = result.page.area();
    const std::size_t here = std::min(JOINTS_ON_A_PAGE, kinds.size() - first);
    const std::size_t across = here == 1 ? 1 : 2, down = here > 2 ? 2 : 1;
    const double width = area.width / static_cast<double>(across), height = area.height / static_cast<double>(down);
    for (std::size_t i = 0; i < here; ++i) {
        const Rect cell{.x = area.x + width * static_cast<double>(i % across), .y = area.y + area.height - height * static_cast<double>(i / across + 1), .width = width, .height = height};
        if (!show(result.page, work, kinds[first + i], cell))
            result.page.text({cell.x + cell.width / 2, cell.y + cell.height / 2}, "The lines of this joint could not be computed.", 3, "middle");
    }
    return result;
}

} // namespace plans
