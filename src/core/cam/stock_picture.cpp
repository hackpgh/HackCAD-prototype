#include "core/cam/stock_picture.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using kernel::Vec3;

constexpr int SIDE = Heights::SIDE;
/** Neighbours that differ by no more than so many cells belong to one slope, which is lit as one; more is a wall. */
constexpr float SLOPE = 2;

struct Way {
    int column, row;
};
constexpr std::array<Way, 4> WAYS{{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};

/** The cells of a tile, from the first to before the last. */
struct Part {
    int left, right, front, back;
    Part(const Grid &grid, int across, std::size_t tile)
        : left(static_cast<int>(tile % static_cast<std::size_t>(across)) * SIDE), right(std::min(left + SIDE, grid.columns)), front(static_cast<int>(tile / static_cast<std::size_t>(across)) * SIDE),
          back(std::min(front + SIDE, grid.rows)) {}
};

/** What is seen of a cell from one side. */
struct Look {
    float height = 0, east = 0, north = 0; ///< How much its slope rises for each mm.
    bool there = false, cut = false;
    bool operator==(const Look &) const = default;
};

class Builder {
  public:
    Builder(const Stock &now, const Stock &first, std::size_t tile) : now_(now), first_(first), grid_(now.top.grid()), part_(grid_, now.top.across(), tile) {}

    kernel::Mesh build() {
        if (part_.left >= part_.right || part_.front >= part_.back)
            return {};
        for (const auto face : {Face::top, Face::underside})
            floors(face);
        for (const auto &way : WAYS)
            walls(way);
        return std::move(mesh_);
    }

  private:
    Look look(Face face, int column, int row) const {
        Look one;
        one.there = now_.thickness(column, row) > 0;
        if (!one.there)
            return one;
        const auto &side = now_.side(face);
        one.height = side.at(column, row);
        one.cut = one.height != first_.side(face).at(column, row);
        const auto slope = [&](int across, int up) {
            float sum = 0;
            int found = 0;
            for (const int way : {-1, 1}) {
                const int c = column + way * across, r = row + way * up;
                if (!grid_.holds(c, r) || now_.thickness(c, r) <= 0)
                    continue;
                if (const float off = side.at(c, r) - one.height; std::abs(off) <= SLOPE * static_cast<float>(grid_.cell)) {
                    sum += off * static_cast<float>(way);
                    ++found;
                }
            }
            return found == 0 ? 0 : sum / (static_cast<float>(found) * static_cast<float>(grid_.cell));
        };
        one.east = slope(1, 0);
        one.north = slope(0, 1);
        return one;
    }

    /** Cells that look the same become one rectangle. */
    void floors(Face face) {
        const int columns = part_.right - part_.left, rows = part_.back - part_.front;
        std::vector<Look> looks(static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows));
        const auto at = [&](int column, int row) -> Look & { return looks[static_cast<std::size_t>(row) * static_cast<std::size_t>(columns) + static_cast<std::size_t>(column)]; };
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column)
                at(column, row) = look(face, part_.left + column, part_.front + row);
        const float up = face == Face::top ? 1.F : -1.F;
        for (int row = 0; row < rows; ++row)
            for (int column = 0; column < columns; ++column) {
                const Look one = at(column, row);
                if (!one.there)
                    continue;
                int right = column + 1, back = row + 1;
                while (right < columns && at(right, row) == one)
                    ++right;
                const auto same = [&](int next) {
                    for (int c = column; c < right; ++c)
                        if (!(at(c, next) == one))
                            return false;
                    return true;
                };
                while (back < rows && same(back))
                    ++back;
                for (int r = row; r < back; ++r)
                    for (int c = column; c < right; ++c)
                        at(c, r).there = false;
                const double x = x_of(part_.left + column), far_x = x_of(part_.left + right), y = y_of(part_.front + row), far_y = y_of(part_.front + back), z = up * one.height;
                const Vec3 normal = unit({-one.east, -one.north, up});
                std::array<Vec3, 4> corners{{{x, y, z}, {far_x, y, z}, {far_x, far_y, z}, {x, far_y, z}}};
                if (face == Face::underside)
                    std::swap(corners[1], corners[3]);
                add(corners, normal, one.cut ? Skin::cut : Skin::whole);
            }
    }

    /** A piece of the outside of a cell towards its neighbour. */
    struct Wall {
        float low = 0, high = 0;
        Vec3 normal = {};
        Skin skin = Skin::cut;
        bool operator==(const Wall &other) const {
            return low == other.low && high == other.high && skin == other.skin && normal.x == other.normal.x && normal.y == other.normal.y && normal.z == other.normal.z;
        }
    };

    /** The pieces of a cell that its neighbour does not cover: one above it and one below it at the most. */
    std::array<Wall, 2> between(int column, int row, const Way &way) const {
        std::array<Wall, 2> result;
        if (now_.thickness(column, row) <= 0)
            return result;
        const float high = now_.top.at(column, row), low = -now_.underside.at(column, row);
        const Vec3 aside{static_cast<double>(way.column), static_cast<double>(way.row), 0};
        const int c = column + way.column, r = row + way.row;
        if (!grid_.holds(c, r) || now_.thickness(c, r) <= 0) {
            result[0] = {.low = low, .high = high, .normal = aside, .skin = grid_.holds(c, r) && first_.thickness(c, r) > 0 ? Skin::cut : Skin::whole};
            return result;
        }
        const float other_high = now_.top.at(c, r), other_low = -now_.underside.at(c, r);
        const auto normal = [&](Face face, float step) {
            if (step > SLOPE * static_cast<float>(grid_.cell))
                return aside;
            const auto one = look(face, column, row);
            return unit({-one.east, -one.north, face == Face::top ? 1.F : -1.F});
        };
        if (other_high < high)
            result[0] = {.low = std::max(low, other_high), .high = high, .normal = normal(Face::top, high - other_high)};
        if (other_low > low)
            result[1] = {.low = low, .high = std::min(high, other_low), .normal = normal(Face::underside, other_low - low)};
        return result;
    }

    void walls(const Way &way) {
        const bool upright = way.column != 0; // the wall runs along Y
        const int lines = upright ? part_.right - part_.left : part_.back - part_.front, cells = upright ? part_.back - part_.front : part_.right - part_.left;
        for (int line = 0; line < lines; ++line) {
            std::array<Wall, 2> run;
            int from = 0;
            for (int cell = 0; cell <= cells; ++cell) {
                std::array<Wall, 2> here;
                if (cell < cells)
                    here = between(part_.left + (upright ? line : cell), part_.front + (upright ? cell : line), way);
                if (cell > 0 && here == run)
                    continue;
                for (const auto &wall : run)
                    if (wall.high > wall.low)
                        stand(wall, way, line, from, cell);
                run = here;
                from = cell;
            }
        }
    }

    void stand(const Wall &wall, const Way &way, int line, int from, int to) {
        const bool upright = way.column != 0;
        const int edge = line + (way.column + way.row > 0 ? 1 : 0);
        const auto place = [&](int cell, float z) {
            return upright ? Vec3{x_of(part_.left + edge), y_of(part_.front + cell), z} : Vec3{x_of(part_.left + cell), y_of(part_.front + edge), z};
        };
        std::array<Vec3, 4> corners{place(from, wall.low), place(to, wall.low), place(to, wall.high), place(from, wall.high)};
        if (way.column < 0 || way.row > 0)
            std::swap(corners[1], corners[3]);
        add(corners, wall.normal, wall.skin);
    }

    double x_of(int column) const { return grid_.low.x + column * grid_.cell; }
    double y_of(int row) const { return grid_.low.y + row * grid_.cell; }

    static Vec3 unit(const std::array<float, 3> &one) {
        const double size = std::hypot(one[0], one[1], one[2]);
        return {one[0] / size, one[1] / size, one[2] / size};
    }

    /** Corners go counter-clockwise as they are seen from outside. */
    void add(const std::array<Vec3, 4> &corners, const Vec3 &normal, Skin skin) {
        const auto first = static_cast<std::uint32_t>(mesh_.points.size());
        for (const auto &corner : corners)
            mesh_.points.push_back({corner, normal});
        mesh_.triangles.push_back({{first, first + 1, first + 2}, static_cast<std::uint32_t>(skin)});
        mesh_.triangles.push_back({{first, first + 2, first + 3}, static_cast<std::uint32_t>(skin)});
    }

    const Stock &now_, &first_;
    const Grid &grid_;
    Part part_;
    kernel::Mesh mesh_;
};

/** Whether the cells of a tile along its edge towards `way` differ between two moments, so that its neighbour there has other walls. */
bool edge_differs(const Stock &one, const Stock &two, std::size_t tile, const Way &way) {
    const Part part(one.top.grid(), one.top.across(), tile);
    const int left = way.column > 0 ? part.right - 1 : part.left, right = way.column < 0 ? part.left + 1 : part.right;
    const int front = way.row > 0 ? part.back - 1 : part.front, back = way.row < 0 ? part.front + 1 : part.back;
    for (int row = front; row < back; ++row)
        for (int column = left; column < right; ++column)
            if (one.top.at(column, row) != two.top.at(column, row) || one.underside.at(column, row) != two.underside.at(column, row))
                return true;
    return false;
}

} // namespace

std::vector<std::size_t> StockPicture::show(Stock stock) {
    const auto before = std::exchange(now_, std::move(stock));
    std::vector<std::size_t> changed;
    const auto across = now_->top.across(), up = now_->top.up();
    for (std::size_t tile = 0; tile < tiles(); ++tile) {
        if (before && now_->top.same_tile(before->top, tile) && now_->underside.same_tile(before->underside, tile))
            continue;
        changed.push_back(tile);
        if (!before)
            continue;
        for (const auto &way : WAYS) {
            const int c = static_cast<int>(tile % static_cast<std::size_t>(across)) + way.column, r = static_cast<int>(tile / static_cast<std::size_t>(across)) + way.row;
            if (c >= 0 && r >= 0 && c < across && r < up && edge_differs(*before, *now_, tile, way))
                changed.push_back(static_cast<std::size_t>(r) * static_cast<std::size_t>(across) + static_cast<std::size_t>(c));
        }
    }
    std::ranges::sort(changed);
    const auto twice = std::ranges::unique(changed);
    changed.erase(twice.begin(), twice.end());
    return changed;
}

// trace: R-CAM-021.C1
kernel::Mesh StockPicture::tile(std::size_t tile) const { return now_ && tile < tiles() ? Builder(*now_, first_, tile).build() : kernel::Mesh{}; }

} // namespace core::cam
