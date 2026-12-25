/**
 * @file
 * The commands for sections and details of a sheet (R-DRW-006, R-DRW-007): `add_section` across a view, `add_detail` of a circle on
 * one, and `hide_depth_hint`, after which the sheet no longer says that its part has hidden depths.
 */
#include "core/drawing/change_sheet.h"
#include "core/drawing/layout.h"
#include "core/drawing/sections.h"
#include "core/kernel/splits.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::drawing {
namespace {

using kernel::Point2;

/** The shortest line and the smallest circle that people draw on purpose, on paper (mm). */
constexpr double SHORTEST = 0.5;

std::optional<Point2> point_in(const json::Value &args, std::string_view name) {
    const auto *point = args.member(name);
    return point ? std::optional(Point2{number_in(*point, "x").value_or(0), number_in(*point, "y").value_or(0)}) : std::nullopt;
}

/** The view that a section or a detail is taken from, with its bodies. */
struct Origin {
    std::shared_ptr<const Evaluated> bodies;
    const SheetView *view = nullptr;
    Place place;
    Point2 in_model(const Point2 &paper) const {
        const auto &p = place.paper;
        return {p.middle.x + (paper.x - p.x) / p.scale, p.middle.y + (paper.y - p.y) / p.scale};
    }
};

std::variant<Origin, Refusal> origin_of(const Model &before, const Sheet &sheet, const json::Value &args, const std::string &what) {
    const auto kind = text_in(args, "view");
    const auto *view = view_of(sheet, kind);
    if (!view)
        return Refusal{"`args.view` names no view of this sheet: " + kind};
    auto bodies = Evaluated::of(before, {});
    auto place = place_in(*bodies, sheet, kind);
    if (!place)
        return Refusal{"This view shows no part"};
    if (!place->outlook.flat() || place->outlook.ring)
        return Refusal{"Take a " + what + " from a flat view that is no detail"};
    return Origin{.bodies = std::move(bodies), .view = view, .place = *std::move(place)};
}

/** Notes the corner or the round edge that a point was put on; the point is then exactly there. */
void put_on(std::optional<Anchor> &on, Point2 &point, const json::Value &args, std::string_view name, const Origin &origin, const Sheet &sheet) {
    const auto *given = args.member(name);
    if (!given)
        return;
    if (auto found = held(*origin.bodies, sheet, origin.place.outlook.look, anchor_of(*given)); found && !found->guessed) {
        on = std::move(found->anchor);
        point = found->at;
    }
}

/** A new view taken from another, shown as that one is. */
SheetView taken_from(const Origin &origin, std::string kind, const Point2 &at, Taken taken) {
    auto view = *origin.view;
    view.kind = std::move(kind);
    view.x = at.x;
    view.y = at.y;
    view.free = false;
    view.taken = std::move(taken);
    view.unknown = {};
    return view;
}

Outcome add_section(const Model &before, const json::Value &args) {
    return with_sheet(before, args, [&](Sheet &sheet, Applied &) -> std::optional<Refusal> {
        const auto found = origin_of(before, sheet, args, "section");
        if (const auto *refused = std::get_if<Refusal>(&found))
            return *refused;
        const auto &origin = std::get<Origin>(found);
        const auto at = *point_in(args, "at");
        Taken taken{.of = origin.view->kind, .from = origin.in_model(*point_in(args, "from")), .to = origin.in_model(*point_in(args, "to"))};
        put_on(taken.from_on, taken.from, args, "fromOn", origin, sheet);
        put_on(taken.to_on, taken.to, args, "toOn", origin, sheet);
        Point2 way{taken.to.x - taken.from.x, taken.to.y - taken.from.y};
        const double size = std::hypot(way.x, way.y);
        if (size * origin.place.paper.scale < SHORTEST)
            return Refusal{"The two points of the line are too close together"};
        // Drawn from either end, the line is the same: to the right, or up when it is upright.
        if (way.x < -1e-6 * size || (std::abs(way.x) <= 1e-6 * size && way.y < 0)) {
            std::swap(taken.from, taken.to);
            std::swap(taken.from_on, taken.to_on);
            way = {-way.x, -way.y};
        }
        // The section is put where one sees it from (third angle), or beyond the part (first angle).
        const auto side = origin.in_model(at);
        const bool on_left = way.x * (side.y - taken.from.y) - way.y * (side.x - taken.from.x) > 0;
        taken.back = on_left == (sheet.projection != "first");
        const auto outlook = section_of(origin.place.outlook.look, taken);
        const auto &shapes = origin.place.gathered.shapes;
        if (std::none_of(shapes.begin(), shapes.end(), [&](const auto &shape) {
                const auto loops = kernel::section(shape, *outlook.cut);
                return loops && !loops->empty();
            }))
            return Refusal{"The line does not cross the part"};
        auto view = taken_from(origin, "section-" + next_letter(sheet), at, std::move(taken));
        view.hidden = false; // what lies behind the cut is seen; more dashed lines would only be in the way
        if (const auto parent = line_with(sheet, view))
            (parent->shares_x ? view.x : view.y) = parent->shares_x ? origin.view->x : origin.view->y;
        sheet.views.push_back(std::move(view));
        return std::nullopt;
    });
}

Outcome add_detail(const Model &before, const json::Value &args) {
    return with_sheet(before, args, [&](Sheet &sheet, Applied &) -> std::optional<Refusal> {
        const auto found = origin_of(before, sheet, args, "detail");
        if (const auto *refused = std::get_if<Refusal>(&found))
            return *refused;
        const auto &origin = std::get<Origin>(found);
        const double radius = *number_in(args, "radius");
        if (radius < SHORTEST)
            return Refusal{"The circle is too small"};
        Taken taken{.of = origin.view->kind, .from = origin.in_model(*point_in(args, "centre")), .to = {}, .radius = radius / origin.place.paper.scale};
        put_on(taken.from_on, taken.from, args, "on", origin, sheet);
        auto place = origin.place;
        place.outlook.ring = Ring{.centre = taken.from, .radius = taken.radius};
        const auto lines = lines_of(place, *origin.view);
        if (lines && (*lines)->marks.empty())
            return Refusal{"There is nothing to show inside the circle"};
        auto view = taken_from(origin, "detail-" + next_letter(sheet), *point_in(args, "at"), std::move(taken));
        view.scale = number_in(args, "scale").value_or(origin.place.paper.scale * 2); // R-DRW-006 C4
        sheet.views.push_back(std::move(view));
        return std::nullopt;
    });
}

Outcome hide_depth_hint(const Model &before, const json::Value &args) {
    return with_sheet(before, args, [](Sheet &sheet, Applied &) -> std::optional<Refusal> {
        sheet.depth_hint_off = true;
        return std::nullopt;
    });
}

} // namespace

std::vector<Command> section_commands() {
    return {{"add_section", &add_section, &always_needs_bodies}, {"add_detail", &add_detail, &always_needs_bodies}, {"hide_depth_hint", &hide_depth_hint}};
}

} // namespace core::drawing
