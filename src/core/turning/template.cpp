#include "core/turning/template.h"

#include "core/drawing/layout.h"
#include "core/sketch/curves.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace turning {
namespace {

using kernel::Point2;
using sketch::Curve;
using sketch::Vec;

constexpr double SAME = 1e-6;
constexpr double HEAD = 8;                       ///< For the name and the number of the page.
constexpr double TAG = 7;                        ///< From one number of a station to the next, beside it or above it.
constexpr double PAST = 3;                       ///< How far the mark of a station goes past the outline.
constexpr double CROSS = 3;                      ///< Half of a cross mark.
constexpr double BELOW = 16;                     ///< From the outline to the table: the cross marks and where to tape.
constexpr double WORDS = 6;                      ///< For the words under the check square.
constexpr double ROW = 6, COLUMN = 80, SIDE = 45; ///< A row and the width of the table, and the room beside it for the check square.

/** Puts what is measured from the axis and the top end on a page. */
struct Placed {
    double from, axis;
    Point2 at(Vec point) const { return {MARGIN - point.y - from, axis + point.x}; }
    Point2 mirrored(Vec point) const { return at({-point.x, point.y}); }
};

Mark line(const char *style, Point2 a, Point2 b) { return {style, "line", {a.x, a.y, b.x, b.y}}; }

/** The pieces of a curve between two distances from the top end, as ranges of its t. */
std::vector<std::pair<double, double>> within(const Curve &curve, double from, double to) {
    std::vector<double> cuts{curve.from, curve.to};
    for (const double edge : {-from, -to}) {
        if (curve.straight) {
            if (std::abs(curve.along.y) > SAME)
                cuts.push_back((edge - curve.middle.y) / curve.along.y);
            continue;
        }
        const double radius = sketch::length(curve.along), turn = std::atan2(curve.across.y, curve.along.y), high = (edge - curve.middle.y) / radius;
        if (std::abs(high) < 1)
            for (const double way : {std::acos(high), -std::acos(high)})
                cuts.push_back(curve.within(turn + way));
    }
    std::erase_if(cuts, [&](double t) { return t < curve.from || t > curve.to; });
    std::ranges::sort(cuts);
    std::vector<std::pair<double, double>> pieces;
    for (std::size_t i = 0; i + 1 < cuts.size(); ++i) {
        const double middle = -curve.at((cuts[i] + cuts[i + 1]) / 2).y;
        if (cuts[i + 1] - cuts[i] > 1e-9 && middle > from - SAME && middle < to + SAME)
            pieces.emplace_back(cuts[i], cuts[i + 1]);
    }
    return pieces;
}

/** A piece of the outline and its other half. */
void add(std::vector<Mark> &marks, const Curve &curve, double a, double b, const Placed &page) {
    for (const bool other : {false, true}) {
        const auto on = [&](Vec point) { return other ? page.mirrored(point) : page.at(point); };
        const auto start = on(curve.at(a)), end = on(curve.at(b));
        if (curve.straight) {
            marks.push_back(line("outline", start, end));
            continue;
        }
        const auto centre = on(curve.middle);
        const double radius = sketch::length(curve.along);
        if (curve.closed() && b - a > 2 * std::numbers::pi - SAME) {
            marks.push_back({"outline", "circle", {centre.x, centre.y, radius}});
            continue;
        }
        double first = std::atan2(start.y - centre.y, start.x - centre.x), last = std::atan2(end.y - centre.y, end.x - centre.x);
        if ((sketch::cross(curve.along, curve.across) > 0) == other) // on the other half it runs the other way round
            std::swap(first, last);
        while (last <= first)
            last += 2 * std::numbers::pi;
        marks.push_back({"outline", "arc", {centre.x, centre.y, radius, first, last}});
    }
}

/** How many tags are under that of each station, so that none lies on another. */
std::vector<std::size_t> levels(const std::vector<Station> &stations) {
    std::vector<double> last; // on each level
    std::vector<std::size_t> all;
    for (const auto &station : stations) {
        const auto level = std::size_t(std::ranges::find_if(last, [&](double at) { return station.from_top - at >= TAG; }) - last.begin());
        if (level == last.size())
            last.push_back(0);
        last[level] = station.from_top;
        all.push_back(level);
    }
    return all;
}

} // namespace

// trace: R-WOOD-014.C1, C2, C3, C4
std::variant<Template, std::string> template_of(const sketch::Sketch &profile, const Room &blank, std::optional<double> square, const std::string &size) {
    Template made;
    made.paper = *core::drawing::paper_of(size, false);
    made.check = blank.units == core::Units::mm ? 25 : 25.4;
    made.square = {made.paper.x - MARGIN - made.check, MARGIN + WORDS};
    made.row_height = ROW;
    made.row_width = COLUMN;
    made.stations = stations(profile);
    std::vector<Curve> curves;
    double half = square ? blank.side / 2 : 0;
    for (const auto *entity : outline(profile))
        for (const auto &curve : sketch::curves_of(profile, *entity)) {
            const auto [least, most] = reach(curve);
            half = std::max({half, -least, most});
            curves.push_back(curve);
        }

    const auto level = levels(made.stations);
    const double tags = level.empty() ? 0 : TAG * double(*std::ranges::max_element(level) + 1);
    const double axis = made.paper.y - MARGIN - HEAD - tags - PAST - half, free = axis - half - BELOW;
    if (free < made.square.y + made.check)
        return size == "Letter" ? "This part is too wide for Letter paper. Choose Tabloid" : "This part is too wide for a template on Tabloid paper";

    const double usable = made.paper.x - 2 * MARGIN, step = usable - OVERLAP;
    const auto count = std::size_t(std::max(1.0, std::ceil((blank.length - OVERLAP) / step - SAME)));
    for (std::size_t i = 0; i < count; ++i) {
        const double from = double(i) * step, to = std::min(from + usable, blank.length), top = square.value_or(0);
        Page page{.from = from, .to = to, .marks = {}, .tags = {}, .tapes = {}, .rows = {}};
        const Placed on{from, axis};
        const auto along = [&](const char *style, double x, double a, double b) { page.marks.push_back(line(style, on.at({x, -a}), on.at({x, -b}))); };
        along("centre", 0, from, to);
        if (from < top) {
            const double end = std::min(to, top);
            along("square", -half, from, end);
            along("square", half, from, end);
            for (const double at : {0.0, top})
                if (at >= from - SAME && at <= to + SAME)
                    page.marks.push_back(line("square", on.at({-half, -at}), on.at({half, -at})));
        }
        if (std::max(from, top) < to)
            for (const auto &curve : curves)
                for (const auto &[a, b] : within(curve, std::max(from, top), to))
                    add(page.marks, curve, a, b, on);
        for (std::size_t k = 0; k < made.stations.size(); ++k) {
            const auto &station = made.stations[k];
            if (station.from_top < from - SAME || station.from_top > to + SAME)
                continue;
            const double up = half + PAST + TAG * double(level[k]);
            page.marks.push_back(line("station", on.at({-half - PAST, -station.from_top}), on.at({up, -station.from_top})));
            page.tags.push_back({k + 1, on.at({up + TAG / 2, -station.from_top})});
        }
        const auto cross = [&](double at) {
            for (const double beside : {-half - PAST - CROSS - 2, half + PAST + CROSS + 2}) {
                const auto place = on.at({beside, -at});
                page.marks.push_back(line("cross", {place.x - CROSS, place.y}, {place.x + CROSS, place.y}));
                page.marks.push_back(line("cross", {place.x, place.y - CROSS}, {place.x, place.y + CROSS}));
            }
        };
        for (const std::size_t seam : {i, i + 1}) // the one on its left and the one on its right
            if (seam > 0 && seam < count) {
                const double at = double(seam) * step;
                cross(at);
                cross(at + OVERLAP);
                page.tapes.push_back(on.at({-half - PAST - 2 * CROSS - 5, -at - OVERLAP / 2})); // below the arms of the marks
            }
        made.pages.push_back(std::move(page));
    }

    const auto columns = std::size_t((usable - SIDE) / COLUMN);
    for (std::size_t next = 0, i = 0; next < made.stations.size(); ++i) {
        if (i == made.pages.size())
            made.pages.emplace_back(); // more stations than there is room below the profile
        const double high = i < count ? free : made.paper.y - MARGIN - HEAD;
        const auto room = std::size_t(std::max(2.0, std::floor((high - MARGIN) / ROW))) - 1; // one is the heading
        for (std::size_t column = 0; column < columns && next < made.stations.size(); ++column) {
            const auto rows = std::min(room, made.stations.size() - next);
            made.pages[i].rows.push_back({{MARGIN + double(column) * COLUMN, high}, next, rows});
            next += rows;
        }
    }
    return made;
}

} // namespace turning
