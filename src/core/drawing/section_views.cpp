#include "core/drawing/section_views.h"

#include "core/drawing/hatching.h"
#include "core/drawing/layout.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>

namespace core::drawing {
namespace {

using kernel::Point2;

/** How far a cutting line reaches past its view, how long its arrows are, and how far its letters stand off, on paper (mm). */
constexpr double LINE_PAST = 5, ARROW = 8, LETTER_OFF = 4;

/** The ends of a line through two points where it leaves a box that is larger by LINE_PAST; the points when it misses that. */
std::pair<Point2, Point2> across(const Point2 &from, const Point2 &to, const std::pair<Point2, Point2> &box) {
    const Point2 way{to.x - from.x, to.y - from.y};
    double first = -1e300, last = 1e300;
    const auto keep_between = [&](double at, double by, double low, double high) {
        if (std::abs(by) < 1e-12) {
            if (at < low || at > high)
                last = first;
            return;
        }
        const double a = (low - at) / by, b = (high - at) / by;
        first = std::max(first, std::min(a, b));
        last = std::min(last, std::max(a, b));
    };
    keep_between(from.x, way.x, box.first.x - LINE_PAST, box.second.x + LINE_PAST);
    keep_between(from.y, way.y, box.first.y - LINE_PAST, box.second.y + LINE_PAST);
    if (last <= first)
        return {from, to};
    return {{from.x + way.x * first, from.y + way.y * first}, {from.x + way.x * last, from.y + way.y * last}};
}

json::Value cutting_json(const SheetView &view, const Taken &taken, const Place &place) {
    json::Object one{{"view", text(view.kind)}, {"letter", text(letter_of(view))}};
    json::Array arrows, letters;
    const auto letter_at = [&](double x, double y) { letters.push_back({numbers_json({x, y})}); };
    const auto from = place.paper.at(taken.from);
    if (taken.radius > 0) {
        const double radius = taken.radius * place.paper.scale, off = (radius + LETTER_OFF) * std::numbers::sqrt2 / 2;
        one.emplace("form", text("circle"));
        one.emplace("numbers", json::Value{numbers_json({from.x, from.y, radius})});
        letter_at(from.x + off, from.y + off);
    } else {
        const auto ends = across(from, place.paper.at(taken.to), {place.paper.at(place.box.first), place.paper.at(place.box.second)});
        const auto along = looks_along(taken);
        const Point2 way = taken.back ? Point2{-along.y, along.x} : Point2{along.y, -along.x}; // of the line, from its first end
        one.emplace("form", text("line"));
        one.emplace("numbers", json::Value{numbers_json({ends.first.x, ends.first.y, ends.second.x, ends.second.y})});
        for (const auto &[end, out] : {std::pair{ends.first, -LETTER_OFF}, std::pair{ends.second, LETTER_OFF}}) {
            arrows.push_back({numbers_json({end.x, end.y, end.x + along.x * ARROW, end.y + along.y * ARROW})});
            letter_at(end.x + along.x * ARROW / 2 + way.x * out, end.y + along.y * ARROW / 2 + way.y * out);
        }
    }
    one.emplace("arrows", json::Value{std::move(arrows)});
    one.emplace("letters", json::Value{std::move(letters)});
    return {std::move(one)};
}

} // namespace

std::string title_of(const Sheet &sheet, const SheetView &view) {
    if (!view.taken)
        return {};
    const auto letter = letter_of(view);
    return view.taken->radius > 0 ? "Detail " + letter + ", " + scale_text(view.scale > 0 ? view.scale : sheet.scale) : letter + "-" + letter;
}

json::Array cuts_json(const Place &place, const ViewLines &lines) {
    json::Array cuts;
    for (const auto &hatch : hatching_of(lines.cuts, place.paper, place.outlook.ring)) {
        json::Array strokes;
        for (const auto &[from, to] : hatch.strokes)
            strokes.push_back({numbers_json({from.x, from.y, to.x, to.y})});
        cuts.push_back({json::Object{{"body", text(place.gathered.ids[hatch.body])}, {"angle", number(hatch.angle)}, {"strokes", {std::move(strokes)}}}});
    }
    return cuts;
}

json::Array cuttings_json(const Evaluated &bodies, const Sheet &sheet, const std::string &kind, const Place &place) {
    json::Array cuttings;
    for (const auto &view : sheet.views)
        if (view.taken && view.taken->of == kind)
            cuttings.push_back(cutting_json(view, now_of(bodies, sheet, *view.taken, place.outlook.look), place));
    return cuttings;
}

} // namespace core::drawing
