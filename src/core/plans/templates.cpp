#include "core/plans/templates.h"

#include "core/turning/template.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace plans {
namespace {

using Form = kernel::Shadow::Form;
using turning::MARGIN;
using turning::OVERLAP;

constexpr double HEAD = 30;         ///< Above the drawing, for the words and the check square (mm).
constexpr std::size_t CELLS = 500;  ///< Of the longer side when the outside of a part is looked for.
constexpr double INCH = 25.4;
constexpr double CROSS = 4;         ///< From the middle of a cross to its ends.

kernel::Result<std::shared_ptr<const core::drawing::ViewLines>> lines_from(const Part &part, const std::string &side) {
    return core::drawing::lines_of({part.shape}, {.bodies = {part.key}, .kind = side, .hidden = false, .smooth = false});
}

double turn_of(const kernel::Shadow &shape) {
    double turn = shape.numbers[4] - shape.numbers[3];
    while (turn <= 0)
        turn += 2 * std::numbers::pi;
    return turn;
}

/** Points along a mark, close enough to know which pages it is on. */
std::vector<Point2> along(const kernel::Shadow &shape) {
    const auto &n = shape.numbers;
    std::vector<Point2> result;
    if (shape.form == Form::circle || shape.form == Form::arc) {
        const double from = shape.form == Form::arc ? n[3] : 0, turn = shape.form == Form::arc ? turn_of(shape) : 2 * std::numbers::pi;
        for (int i = 0; i <= 64; ++i)
            result.push_back({n[0] + n[2] * std::cos(from + turn * i / 64), n[1] + n[2] * std::sin(from + turn * i / 64)});
    } else if (shape.form == Form::line) {
        for (int i = 0; i <= 64; ++i)
            result.push_back({n[0] + (n[2] - n[0]) * i / 64, n[1] + (n[3] - n[1]) * i / 64});
    } else if (shape.form == Form::ellipse) {
        const double x = n[2] - n[0], y = n[3] - n[1], focus = std::hypot(x, y), large = std::hypot(focus, n[4]);
        const Point2 way = focus > 1e-9 ? Point2{x / focus, y / focus} : Point2{1, 0};
        for (int i = 0; i <= 64; ++i) {
            const double a = large * std::cos(2 * std::numbers::pi * i / 64), b = n[4] * std::sin(2 * std::numbers::pi * i / 64);
            result.push_back({n[0] + way.x * a - way.y * b, n[1] + way.y * a + way.x * b});
        }
    } else if (shape.form == Form::curve) {
        for (std::size_t i = 0; i + 1 < n.size(); i += 2)
            result.push_back({n[i], n[i + 1]});
    }
    return result;
}

/** What lies outside of a part as it is seen from a side, on a grid. */
class Outside {
  public:
    Outside(const kernel::Mesh &mesh, const kernel::Look &look, const Point2 &low, const Point2 &high) {
        cell_ = std::max(high.x - low.x, high.y - low.y) / static_cast<double>(CELLS);
        low_ = {low.x - 3 * cell_, low.y - 3 * cell_};
        wide_ = static_cast<std::size_t>((high.x - low.x) / cell_) + 7;
        tall_ = static_cast<std::size_t>((high.y - low.y) / cell_) + 7;
        cells_.assign(wide_ * tall_, FREE);
        for (const auto &triangle : mesh.triangles)
            fill({core::drawing::seen_at(look, mesh.points[triangle.points[0]].position), core::drawing::seen_at(look, mesh.points[triangle.points[1]].position),
                  core::drawing::seen_at(look, mesh.points[triangle.points[2]].position)});
        std::vector<std::size_t> open{0};
        cells_[0] = OUT;
        while (!open.empty()) {
            const auto at = open.back();
            open.pop_back();
            const auto x = at % wide_, y = at / wide_;
            const auto next = [&](std::size_t to) {
                if (cells_[to] == FREE) {
                    cells_[to] = OUT;
                    open.push_back(to);
                }
            };
            if (x > 0)
                next(at - 1);
            if (x + 1 < wide_)
                next(at + 1);
            if (y > 0)
                next(at - wide_);
            if (y + 1 < tall_)
                next(at + wide_);
        }
    }

    double cell() const { return cell_; }

    bool holds(const Point2 &at) const {
        const auto x = static_cast<std::ptrdiff_t>(std::floor((at.x - low_.x) / cell_)), y = static_cast<std::ptrdiff_t>(std::floor((at.y - low_.y) / cell_));
        if (x < 0 || y < 0 || x >= static_cast<std::ptrdiff_t>(wide_) || y >= static_cast<std::ptrdiff_t>(tall_))
            return true;
        return cells_[static_cast<std::size_t>(y) * wide_ + static_cast<std::size_t>(x)] == OUT;
    }

  private:
    enum : std::uint8_t { FREE, PART, OUT };

    /** Marks the cells whose middles are in a triangle. */
    void fill(const std::array<Point2, 3> &t) {
        const double area = (t[1].x - t[0].x) * (t[2].y - t[0].y) - (t[2].x - t[0].x) * (t[1].y - t[0].y);
        if (std::abs(area) < 1e-9)
            return;
        const auto cell = [&](double value, double low) { return static_cast<std::size_t>(std::max(0.0, (value - low) / cell_)); };
        const auto [left, right] = std::minmax({t[0].x, t[1].x, t[2].x});
        const auto [down, up] = std::minmax({t[0].y, t[1].y, t[2].y});
        for (auto y = cell(down, low_.y); y <= std::min(cell(up, low_.y), tall_ - 1); ++y)
            for (auto x = cell(left, low_.x); x <= std::min(cell(right, low_.x), wide_ - 1); ++x) {
                const Point2 at{low_.x + (static_cast<double>(x) + 0.5) * cell_, low_.y + (static_cast<double>(y) + 0.5) * cell_};
                const double b = ((at.x - t[0].x) * (t[2].y - t[0].y) - (t[2].x - t[0].x) * (at.y - t[0].y)) / area;
                const double c = ((t[1].x - t[0].x) * (at.y - t[0].y) - (at.x - t[0].x) * (t[1].y - t[0].y)) / area;
                if (b >= -1e-6 && c >= -1e-6 && b + c <= 1 + 1e-6)
                    cells_[y * wide_ + x] = PART;
            }
    }

    double cell_ = 1;
    Point2 low_;
    std::size_t wide_ = 0, tall_ = 0;
    std::vector<std::uint8_t> cells_;
};

/** Whether a mark that is not straight lies between the part and what is outside of it. */
bool bounds(const kernel::Shadow &shape, const Outside &outside) {
    const auto points = along(shape);
    if (points.size() < 3)
        return false;
    const auto middle = points.size() / 2;
    const auto &before = points[middle - 1], &at = points[middle], &after = points[middle + 1];
    const double x = after.x - before.x, y = after.y - before.y, long_by = std::hypot(x, y);
    if (long_by < 1e-9)
        return false;
    const double by = 2.5 * outside.cell() / long_by;
    return outside.holds({at.x - y * by, at.y + x * by}) != outside.holds({at.x + y * by, at.y - x * by});
}

/** How far a curve goes: small ones are only eased corners. */
double reach(const kernel::Shadow &shape) {
    const auto points = along(shape);
    if (points.empty())
        return 0;
    const auto [left, right] = std::ranges::minmax(points, {}, &Point2::x);
    const auto [low, high] = std::ranges::minmax(points, {}, &Point2::y);
    return std::max(right.x - left.x, high.y - low.y);
}

Point2 size_of(const Part &part, const std::string &side) { return {part.size.x, side == "top" ? part.size.y : part.size.z}; }

/** The lower left corner of a tile, in mm of the drawing. */
Point2 corner_of(const Tiles &tiles, const Tiles::Tile &tile) {
    const auto clip = clip_of(tiles);
    return {static_cast<double>(tile.column) * (clip.width - OVERLAP), static_cast<double>(tile.row) * (clip.height - OVERLAP)};
}

/** Where the drawing begins, in the numbers of its marks. */
Point2 start_of(const Part &part, const std::string &side) {
    return core::drawing::seen_box(*core::drawing::look_of(side), {0, 0, 0}, part.size).first;
}

const Tiles::Tile *beside(const Tiles &tiles, const Tiles::Tile &tile, int columns, int rows, std::size_t &which) {
    for (which = 0; which < tiles.tiles.size(); ++which) {
        const auto &one = tiles.tiles[which];
        if (static_cast<int>(one.column) == static_cast<int>(tile.column) + columns && static_cast<int>(one.row) == static_cast<int>(tile.row) + rows)
            return &one;
    }
    return nullptr;
}

} // namespace

std::optional<std::string> curved_side(const Part &part) {
    const auto mesh = kernel::tessellate(part.shape, 0.2, 10);
    if (!mesh)
        return std::nullopt;
    for (const std::string side : {"top", "front"}) {
        const auto lines = lines_from(part, side);
        if (!lines)
            continue;
        // on the narrow side only curves that go along the part count: the others are rounded edges
        const double least = side == "top" ? std::max(6.0, 0.02 * part.size.x) : 2 * part.size.z;
        std::optional<Outside> outside;
        for (const auto &mark : (*lines)->marks) {
            if (mark.shape.form == Form::line || mark.shape.form == Form::point || reach(mark.shape) < least)
                continue;
            if (!outside) {
                const auto look = *core::drawing::look_of(side);
                const auto [low, high] = core::drawing::seen_box(look, {0, 0, 0}, part.size);
                outside.emplace(*mesh, look, low, high);
            }
            if (bounds(mark.shape, *outside))
                return side;
        }
    }
    return std::nullopt;
}

Rect clip_of(const Tiles &tiles) { return {.x = MARGIN, .y = MARGIN, .width = tiles.paper.x - 2 * MARGIN, .height = tiles.paper.y - 2 * MARGIN - HEAD}; }

std::optional<Tiles> tiles_of(const Part &part, const std::string &side, const std::string &paper) {
    const auto lines = lines_from(part, side);
    if (!lines)
        return std::nullopt;
    const auto start = start_of(part, side);
    std::vector<Point2> points;
    for (const auto &mark : (*lines)->marks)
        for (const auto &at : along(mark.shape))
            points.push_back({at.x - start.x, at.y - start.y});
    std::optional<Tiles> best;
    for (const bool portrait : {false, true}) {
        Tiles tiles{.side = side, .paper = *core::drawing::paper_of(paper, portrait), .size = size_of(part, side), .tiles = {}};
        const auto clip = clip_of(tiles);
        const auto number = [](double size, double each) { return static_cast<std::size_t>(std::max(1.0, std::ceil((size - OVERLAP) / (each - OVERLAP) - 1e-6))); };
        const auto columns = number(tiles.size.x, clip.width), rows = number(tiles.size.y, clip.height);
        for (std::size_t row = rows; row-- > 0;)
            for (std::size_t column = 0; column < columns; ++column) {
                const Tiles::Tile tile{.column = column, .row = row};
                const auto from = corner_of(tiles, tile);
                if (std::ranges::any_of(points, [&](const Point2 &at) { return at.x >= from.x - 0.01 && at.x <= from.x + clip.width && at.y >= from.y - 0.01 && at.y <= from.y + clip.height; }))
                    tiles.tiles.push_back(tile);
            }
        if (!best || tiles.tiles.size() < best->tiles.size())
            best = std::move(tiles);
    }
    return best;
}

Page tile_page(const Part &part, const Tiles &tiles, std::size_t which, const std::vector<std::size_t> &numbers, std::size_t of, core::Units units) {
    Page page(tiles.paper);
    const auto clip = clip_of(tiles);
    const auto &tile = tiles.tiles[which];
    const auto corner = corner_of(tiles, tile), start = start_of(part, tiles.side);
    if (const auto lines = lines_from(part, tiles.side)) {
        // the lower left corner of the clip shows the corner of the tile
        const OnPaper paper{.x = clip.x, .y = clip.y, .scale = 1, .middle = {start.x + corner.x, start.y + corner.y}};
        page.view(tiles.side, paper, {.x = clip.x - corner.x, .y = clip.y - corner.y, .width = tiles.size.x, .height = tiles.size.y}, **lines);
    }
    const double top = clip.y + clip.height, right = clip.x + clip.width;
    const double check = units == core::Units::mm ? 25 : INCH;
    const Point2 square{right - check, top + 2};
    for (const auto &[from, to] : std::array<std::pair<Point2, Point2>, 4>{{{square, {square.x + check, square.y}},
                                                                             {{square.x + check, square.y}, {square.x + check, square.y + check}},
                                                                             {{square.x + check, square.y + check}, {square.x, square.y + check}},
                                                                             {{square.x, square.y + check}, square}}})
        page.line(from, to);
    page.text({square.x + check / 2, square.y + check / 2 + 1}, units == core::Units::mm ? "25 mm" : "1 in", 3, "middle");
    page.text({square.x + check / 2, square.y + check / 2 - 4}, "Measure this", 2.5, "middle");
    const double words = clip.width - check - 6;
    page.text({clip.x, top + 21}, shortened(part.names.front() + " · 1:1 template", words, 5), 5, "left", true);
    page.text({clip.x, top + 15}, shortened("Print at Actual size, not Fit to page. Make " + std::to_string(part.count) + ".", words, 3), 3);
    page.text({clip.x, top + 10},
              shortened(tiles.tiles.size() == 1 ? "On one page" : "Page " + std::to_string(which + 1) + " of " + std::to_string(tiles.tiles.size()) + " of this template. Lay the crosses on each other and tape.",
                        words, 3),
              3);
    page.text({clip.x, top + 5}, "Sheet " + std::to_string(numbers[which]) + " of " + std::to_string(of), 3);
    const auto cross = [&](const Point2 &at) {
        page.line({at.x - CROSS, at.y}, {at.x + CROSS, at.y});
        page.line({at.x, at.y - CROSS}, {at.x, at.y + CROSS});
    };
    std::size_t next = 0;
    for (const int way : {-1, 1}) {
        if (beside(tiles, tile, way, 0, next)) {
            const double x = way < 0 ? clip.x + OVERLAP / 2 : right - OVERLAP / 2;
            cross({x, clip.y + clip.height / 4});
            cross({x, clip.y + clip.height * 3 / 4});
            page.text({way < 0 ? clip.x + 1 : right - 1, clip.y + clip.height / 2}, "Sheet " + std::to_string(numbers[next]) + (way < 0 ? " is left" : " is right"), 2.5, way < 0 ? "left" : "right");
        }
        if (beside(tiles, tile, 0, way, next)) {
            const double y = way < 0 ? clip.y + OVERLAP / 2 : top - OVERLAP / 2;
            cross({clip.x + clip.width / 4, y});
            cross({clip.x + clip.width * 3 / 4, y});
            page.text({clip.x + clip.width / 2, way < 0 ? clip.y + 1 : top - 3.5}, "Sheet " + std::to_string(numbers[next]) + (way < 0 ? " is below" : " is above"), 2.5, "middle");
        }
    }
    return page;
}

} // namespace plans
