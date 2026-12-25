#include "core/drawing/layout.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

/** How much a view may stick out and still count as fitting (mm on paper). */
constexpr double SLACK = 1e-6;
constexpr double INCH = 25.4;
constexpr double TITLE_WIDTH = 170, TITLE_HEIGHT = 30;

/** Where a view of a kind sits in the grid of two columns and two rows; row 1 is the upper one. */
struct Cell {
    const char *kind;
    int column, row;
};

std::vector<Cell> cells_of(const std::string &projection, bool flat) {
    const bool third = projection == "third";
    if (flat)
        return third ? std::vector<Cell>{{"top", 0, 1}, {"bottom", 0, 0}, {"iso", 1, 1}}
                     : std::vector<Cell>{{"bottom", 0, 1}, {"top", 0, 0}, {"iso", 1, 1}};
    return third ? std::vector<Cell>{{"top", 0, 1}, {"iso", 1, 1}, {"front", 0, 0}, {"right", 1, 0}}
                 : std::vector<Cell>{{"right", 0, 1}, {"front", 1, 1}, {"iso", 0, 0}, {"top", 1, 0}};
}

Rect rect_of(const PlacedView &view) {
    return {.x = view.x - view.width / 2, .y = view.y - view.height / 2, .width = view.width, .height = view.height};
}

/** The views at a scale, placed with the lower left corner of their grid at (0, 0). */
std::pair<std::vector<PlacedView>, kernel::Point2> grid(const std::vector<Cell> &cells, const std::vector<ViewSize> &sizes,
                                                        double scale) {
    std::array<double, 2> widths{}, heights{};
    std::vector<std::pair<Cell, ViewSize>> found;
    for (const auto &cell : cells)
        for (const auto &size : sizes)
            if (size.kind == cell.kind) {
                const ViewSize on_paper{.kind = size.kind, .width = size.width * scale, .height = size.height * scale};
                widths[static_cast<std::size_t>(cell.column)] = std::max(widths[static_cast<std::size_t>(cell.column)], on_paper.width);
                heights[static_cast<std::size_t>(cell.row)] = std::max(heights[static_cast<std::size_t>(cell.row)], on_paper.height);
                found.emplace_back(cell, on_paper);
            }
    const double second_column = widths[1] > 0 ? GAP : 0, second_row = heights[1] > 0 && heights[0] > 0 ? GAP : 0;
    std::vector<PlacedView> placed;
    for (const auto &[cell, size] : found) {
        const double x = cell.column == 0 ? widths[0] / 2 : widths[0] + second_column + widths[1] / 2;
        const double y = cell.row == 0 ? heights[0] / 2 : heights[0] + second_row + heights[1] / 2;
        placed.push_back({.kind = size.kind, .x = x, .y = y, .width = size.width, .height = size.height});
    }
    return {placed, {widths[0] + second_column + widths[1], heights[0] + second_row + heights[1]}};
}

/** The views moved so that their grid fits beside the title block; nothing when it does not. */
std::optional<std::vector<PlacedView>> fitted(const std::vector<PlacedView> &views, const kernel::Point2 &extent,
                                              const kernel::Point2 &paper) {
    const auto border = border_of(paper);
    const Rect area{.x = border.x + GAP, .y = border.y + GAP, .width = border.width - 2 * GAP, .height = border.height - 2 * GAP};
    const auto title = title_block_of(paper);
    const Rect keep_off{.x = title.x - GAP, .y = title.y - GAP, .width = title.width + 2 * GAP, .height = title.height + 2 * GAP};
    if (extent.x > area.width + SLACK || extent.y > area.height + SLACK)
        return std::nullopt;
    const std::array across{area.x + (area.width - extent.x) / 2, area.x, area.x + area.width - extent.x};
    const std::array up{area.y + (area.height - extent.y) / 2, area.y + area.height - extent.y, area.y};
    for (const double y : up)
        for (const double x : across) {
            auto moved = views;
            bool good = true;
            for (auto &view : moved) {
                view.x += x;
                view.y += y;
                const auto rect = rect_of(view);
                good = good && inside(rect, area) && !overlap(rect, keep_off);
            }
            if (good)
                return moved;
        }
    return std::nullopt;
}

} // namespace

bool overlap(const Rect &a, const Rect &b) {
    return a.x < b.x + b.width - SLACK && b.x < a.x + a.width - SLACK && a.y < b.y + b.height - SLACK &&
           b.y < a.y + a.height - SLACK;
}

bool inside(const Rect &inner, const Rect &outer) {
    return inner.x >= outer.x - SLACK && inner.y >= outer.y - SLACK && inner.x + inner.width <= outer.x + outer.width + SLACK &&
           inner.y + inner.height <= outer.y + outer.height + SLACK;
}

std::optional<kernel::Point2> paper_of(std::string_view size, bool portrait) {
    std::optional<kernel::Point2> landscape;
    if (size == "Letter")
        landscape = kernel::Point2{11 * INCH, 8.5 * INCH};
    else if (size == "Tabloid")
        landscape = kernel::Point2{17 * INCH, 11 * INCH};
    else if (size == "A4")
        landscape = kernel::Point2{297, 210};
    else if (size == "A3")
        landscape = kernel::Point2{420, 297};
    if (landscape && portrait)
        std::swap(landscape->x, landscape->y);
    return landscape;
}

std::string larger_than(std::string_view size) {
    if (size == "Letter")
        return "Tabloid";
    if (size == "A4")
        return "A3";
    return {};
}

Rect border_of(const kernel::Point2 &paper) {
    return {.x = GAP, .y = GAP, .width = paper.x - 2 * GAP, .height = paper.y - 2 * GAP};
}

Rect title_block_of(const kernel::Point2 &paper) {
    const auto border = border_of(paper);
    return {.x = border.x + border.width - TITLE_WIDTH, .y = border.y, .width = TITLE_WIDTH, .height = TITLE_HEIGHT};
}

std::vector<double> scales_for(Units units) {
    if (units == Units::mm)
        return {2, 1, 1.0 / 2, 1.0 / 5, 1.0 / 10, 1.0 / 20, 1.0 / 50, 1.0 / 100};
    return {1, 1.0 / 2, 1.0 / 4, 1.0 / 8, 1.0 / 16, 1.0 / 32, 1.0 / 64};
}

std::string scale_text(double scale) {
    // Up to two decimals, for a detail at twice 1:5, which is 1:2.5.
    const auto written = [](double times) {
        const long hundredths = std::lround(times * 100);
        std::string text = std::to_string(hundredths / 100);
        if (const long rest = hundredths % 100)
            text += rest % 10 ? (rest < 10 ? ".0" : ".") + std::to_string(rest) : "." + std::to_string(rest / 10);
        return text;
    };
    return scale >= 1 ? written(scale) + ":1" : "1:" + written(1 / scale);
}

std::vector<std::string> kinds_of(bool flat) {
    if (flat)
        return {"top", "bottom", "iso"};
    return {"front", "top", "right", "iso"};
}

SheetPlan plan_sheet(const SheetWish &wish, const std::vector<ViewSize> &sizes) {
    SheetPlan plan;
    const auto paper = paper_of(wish.size, wish.portrait);
    if (!paper)
        return plan;
    plan.paper = *paper;
    const auto cells = cells_of(wish.projection, wish.flat);
    const auto scales = scales_for(wish.units);
    for (const double scale : scales) {
        const auto [views, extent] = grid(cells, sizes, scale);
        if (auto placed = fitted(views, extent, *paper)) {
            plan.fits = true;
            plan.scale = scale;
            plan.views = *std::move(placed);
            return plan;
        }
    }
    plan.scale = scales.back();
    plan.next = larger_than(wish.size);
    plan.message = "Too big for " + wish.size + " at " + scale_text(plan.scale) + " · " +
                   (plan.next.empty() ? std::string("It does not fit any sheet") : "Try " + plan.next);
    return plan;
}

} // namespace core::drawing
