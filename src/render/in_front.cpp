#include "in_front.h"

#include "cut.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace render {
namespace {

constexpr double ENDLESS = std::numeric_limits<double>::infinity();

Vec3 vec(const float *p) { return {p[0], p[1], p[2]}; }

/** A point on the screen. `key` grows with the depth, and evenly over a flat face: the depth itself, or in perspective -1 / depth. */
struct Seen {
    double x = 0, y = 0, key = 0;
};

/** The camera, and the plane of the section, as the mesh of one body has them: so its points need not be moved. */
class Eye {
public:
    Eye(const Camera &camera, const Size &size, const Slice *slice, const Placement &at)
        : m_right(at.unturned(camera.right())), m_up(at.unturned(camera.up())), m_back(at.unturned(camera.back())),
          m_centre(at.back(camera.centre)), m_away(camera.height / 2 / HALF_VIEW), m_scale(size.height / camera.height),
          m_middle{size.width / 2, size.height / 2}, m_perspective(camera.perspective) {
        if (slice)
            m_cut = at.back(slice->cut);
    }

    double depth(const Vec3 &p) const { return m_away - dot(p - m_centre, m_back); }
    double depth_of(double key) const { return m_perspective ? -1 / key : key; }
    /** Millimetres per pixel at a depth. */
    double pixel(double depth) const { return (m_perspective ? depth / m_away : 1) / m_scale; }
    /** Whether a point is too near to the eye, or behind it, to have a place on the screen. */
    bool is_behind(double depth) const { return m_perspective && depth < closest(); }

    Seen see(const Vec3 &p) const {
        const Vec3 from = p - m_centre;
        const double depth = m_away - dot(from, m_back), scale = m_scale * (m_perspective ? m_away / depth : 1);
        return {m_middle.x + dot(from, m_right) * scale, m_middle.y - dot(from, m_up) * scale, m_perspective ? -1 / depth : depth};
    }

    /** The corners of what is seen of a flat piece with up to three corners. */
    template <std::size_t N> std::vector<Seen> &see(const std::array<Vec3, N> &corners, std::vector<Seen> &seen) {
        m_left.assign(corners.begin(), corners.end());
        if (m_cut)
            keep([this](const Vec3 &p) { return -m_cut->ahead(p); });
        if (m_perspective)
            keep([this](const Vec3 &p) { return depth(p) - closest(); });
        seen.clear();
        for (const Vec3 &p : m_left)
            seen.push_back(see(p));
        return seen;
    }

private:
    double closest() const { return m_away * 1e-4; }

    /** Leaves the part of the piece where `inside` is not negative. */
    template <typename Inside> void keep(const Inside &inside) {
        m_next.clear();
        for (std::size_t i = 0; i < m_left.size(); ++i) {
            const Vec3 &a = m_left[i], &b = m_left[(i + 1) % m_left.size()];
            const double here = inside(a), there = inside(b);
            if (here >= 0)
                m_next.push_back(a);
            if ((here < 0) != (there < 0))
                m_next.push_back(a + (b - a) * (here / (here - there)));
        }
        m_left.swap(m_next);
    }

    Vec3 m_right, m_up, m_back, m_centre;
    double m_away, m_scale;
    Vec2 m_middle;
    bool m_perspective;
    std::optional<Cut> m_cut;
    std::vector<Vec3> m_left, m_next;
};

/** A rectangle on the screen that something is in, with the nearest it comes to the eye. */
struct Extent {
    double left = ENDLESS, top = ENDLESS, right = -ENDLESS, bottom = -ENDLESS, nearest = ENDLESS;
    bool is_known = true; ///< False when a part of it is behind the eye.
};

Extent extent_of(const Bounds &box, const Eye &eye) {
    Extent extent;
    for (int i = 0; i < 8; ++i) {
        const Vec3 corner{(i & 1) ? box.high.x : box.low.x, (i & 2) ? box.high.y : box.low.y, (i & 4) ? box.high.z : box.low.z};
        if (eye.is_behind(eye.depth(corner))) {
            extent.is_known = false;
            return extent;
        }
        const Seen seen = eye.see(corner);
        extent = {std::min(extent.left, seen.x), std::min(extent.top, seen.y), std::max(extent.right, seen.x),
                  std::max(extent.bottom, seen.y), std::min(extent.nearest, seen.key), true};
    }
    return extent;
}

/** The part of the screen that the selected bodies are on, in cells that know how near they come there. */
class Cells {
public:
    Cells(const Extent &part, double cell, double room)
        : m_left(part.left - room), m_top(part.top - room), m_cell(cell),
          m_columns(static_cast<int>(std::ceil((part.right - part.left + 2 * room) / cell)) + 1),
          m_rows(static_cast<int>(std::ceil((part.bottom - part.top + 2 * room) / cell)) + 1),
          m_keys(static_cast<std::size_t>(m_columns) * static_cast<std::size_t>(m_rows), ENDLESS) {}

    double cell() const { return m_cell; }
    double farthest() const { return m_farthest; }
    bool is_empty() const { return m_farthest == -ENDLESS; }

    /** Calls `at` with the number of each cell whose middle is in a flat piece, and its key there, until one returns true. */
    template <typename At> bool each(const std::vector<Seen> &piece, const At &at) const {
        for (std::size_t i = 2; i < piece.size(); ++i)
            if (each(piece[0], piece[i - 1], piece[i], at))
                return true;
        return false;
    }

    void take(std::size_t cell, double key) {
        m_keys[cell] = std::min(m_keys[cell], key);
        m_farthest = std::max(m_farthest, key);
    }

    /** Takes the cells that a line goes through, so that what is seen as thin as a line counts too. */
    void take_line(const Seen &from, const Seen &to) {
        const double steps = std::ceil(std::max(std::abs(to.x - from.x), std::abs(to.y - from.y)) / m_cell);
        if (steps > 1e5)
            return; // it goes far out of the view, and the faces beside it count
        for (double i = 0; i <= steps; ++i) {
            const double t = steps > 0 ? i / steps : 0;
            const int column = column_of(from.x + (to.x - from.x) * t), row = row_of(from.y + (to.y - from.y) * t);
            if (column >= 0 && column < m_columns && row >= 0 && row < m_rows)
                take(number(column, row), from.key + (to.key - from.key) * t);
        }
    }

    /** Counts the cells with something in them, so that can_hide() knows at once whether a rectangle has any. */
    void count() {
        m_sums.assign(static_cast<std::size_t>(m_columns + 1) * static_cast<std::size_t>(m_rows + 1), 0);
        for (int row = 0; row < m_rows; ++row)
            for (int column = 0, in_row = 0; column < m_columns; ++column) {
                in_row += m_keys[number(column, row)] < ENDLESS;
                m_sums[number(column + 1, row + 1) + static_cast<std::size_t>(row + 1)] = sum(column + 1, row) + in_row;
            }
    }

    /** Works out the cells that are not at the outline; all of them when nothing else is left. */
    void find_inner() {
        m_inner.assign(m_keys.size(), false);
        bool any = false;
        for (int row = 1; row + 1 < m_rows; ++row)
            for (int column = 1; column + 1 < m_columns; ++column) {
                bool all = true;
                for (int i = 0; i < 9 && all; ++i)
                    all = m_keys[number(column + i % 3 - 1, row + i / 3 - 1)] < ENDLESS;
                m_inner[number(column, row)] = all;
                any = any || all;
            }
        for (std::size_t i = 0; !any && i < m_keys.size(); ++i)
            m_inner[i] = m_keys[i] < ENDLESS;
    }

    /** Works out for each cell which one of the selected bodies is about the nearest to it, by going over all of them twice. */
    void find_near() {
        m_sources.assign(m_keys.size(), -1);
        for (std::size_t i = 0; i < m_keys.size(); ++i)
            if (m_keys[i] < ENDLESS)
                m_sources[i] = static_cast<int>(i);
        const auto look = [&](int column, int row, int by_column, int by_row) {
            const int x = column + by_column, y = row + by_row;
            if (x < 0 || x >= m_columns || y < 0 || y >= m_rows)
                return;
            const int other = m_sources[number(x, y)];
            int &mine = m_sources[number(column, row)];
            if (other >= 0 && (mine < 0 || apart(other, column, row) < apart(mine, column, row)))
                mine = other;
        };
        for (int row = 0; row < m_rows; ++row)
            for (int column = 0; column < m_columns; ++column)
                for (const auto &[x, y] : {std::pair{-1, 0}, {-1, -1}, {0, -1}, {1, -1}})
                    look(column, row, x, y);
        for (int row = m_rows - 1; row >= 0; --row)
            for (int column = m_columns - 1; column >= 0; --column)
                for (const auto &[x, y] : {std::pair{1, 0}, {1, 1}, {0, 1}, {-1, 1}})
                    look(column, row, x, y);
    }

    /** The key of the selected bodies in a cell that is not at their outline. */
    std::optional<double> inner(std::size_t cell) const { return m_inner[cell] ? std::optional(m_keys[cell]) : std::nullopt; }

    /** The key of the cell of the selected bodies nearest to this one, and how many pixels away that is. */
    std::pair<double, double> nearest(std::size_t cell) const {
        const int source = m_sources[cell];
        if (source < 0)
            return {-ENDLESS, ENDLESS};
        const auto columns = static_cast<std::size_t>(m_columns);
        return {m_keys[static_cast<std::size_t>(source)],
                std::sqrt(apart(source, static_cast<int>(cell % columns), static_cast<int>(cell / columns))) * m_cell};
    }

    /** Whether a selected body is in, or up to `room` pixels beside, an extent that is nearer than what is farthest of them. */
    bool can_hide(const Extent &extent, double room) const {
        if (!extent.is_known)
            return true;
        if (extent.nearest >= m_farthest)
            return false;
        const auto limited = [&](double cell, int count) { return static_cast<int>(std::clamp(cell, 0.0, static_cast<double>(count))); };
        const int left = limited(std::floor((extent.left - room - m_left) / m_cell), m_columns);
        const int right = limited(std::floor((extent.right + room - m_left) / m_cell) + 1, m_columns);
        const int top = limited(std::floor((extent.top - room - m_top) / m_cell), m_rows);
        const int bottom = limited(std::floor((extent.bottom + room - m_top) / m_cell) + 1, m_rows);
        return sum(right, bottom) - sum(left, bottom) - sum(right, top) + sum(left, top) > 0;
    }

private:
    std::size_t number(int column, int row) const {
        return static_cast<std::size_t>(row) * static_cast<std::size_t>(m_columns) + static_cast<std::size_t>(column);
    }
    /** How many cells left of a column and above a row have something in them. */
    int sum(int column, int row) const { return m_sums[number(column, row) + static_cast<std::size_t>(row)]; } // a row has one more
    int column_of(double x) const { return static_cast<int>(std::floor((x - m_left) / m_cell)); }
    int row_of(double y) const { return static_cast<int>(std::floor((y - m_top) / m_cell)); }

    /** The square of how many cells one is from another. */
    double apart(int from, int column, int row) const {
        const double x = from % m_columns - column, y = from / m_columns - row;
        return x * x + y * y;
    }

    template <typename At> bool each(const Seen &a, const Seen &b, const Seen &c, const At &at) const {
        const double whole = (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
        if (whole == 0)
            return false;
        const auto limited = [](double cell, int count) { return static_cast<int>(std::clamp(cell, -1.0, static_cast<double>(count))); };
        const auto [left, right] = std::minmax({a.x, b.x, c.x});
        const auto [top, bottom] = std::minmax({a.y, b.y, c.y});
        const int first = std::max(limited(std::ceil((left - m_left) / m_cell - 0.5), m_columns), 0);
        const int last = std::min(limited(std::floor((right - m_left) / m_cell - 0.5), m_columns), m_columns - 1);
        const int low = std::max(limited(std::ceil((top - m_top) / m_cell - 0.5), m_rows), 0);
        const int high = std::min(limited(std::floor((bottom - m_top) / m_cell - 0.5), m_rows), m_rows - 1);
        for (int row = low; row <= high; ++row) {
            const double y = m_top + (row + 0.5) * m_cell - a.y;
            for (int column = first; column <= last; ++column) {
                const double x = m_left + (column + 0.5) * m_cell - a.x;
                const double u = (x * (c.y - a.y) - y * (c.x - a.x)) / whole, v = ((b.x - a.x) * y - (b.y - a.y) * x) / whole;
                constexpr double SIDE = -1e-9;
                if (u < SIDE || v < SIDE || u + v > 1 - SIDE)
                    continue;
                if (at(number(column, row), a.key + u * (b.key - a.key) + v * (c.key - a.key)))
                    return true;
            }
        }
        return false;
    }

    double m_left, m_top, m_cell;
    int m_columns, m_rows;
    double m_farthest = -ENDLESS;
    std::vector<double> m_keys; ///< The nearest of the selected bodies in each cell.
    std::vector<bool> m_inner;
    std::vector<int> m_sums;
    std::vector<int> m_sources;
};

/** The three corners of a triangle of a mesh, by the place of its first one in the list. */
std::array<Vec3, 3> corners_at(const Body &body, std::uint32_t first) {
    return {vec(body.vertices[body.triangles[first]].position), vec(body.vertices[body.triangles[first + 1]].position),
            vec(body.vertices[body.triangles[first + 2]].position)};
}

constexpr double UNITS_APART = 2;   ///< A body that was found stays until it is this far beside the selected ones,
constexpr double PART_OF_GAP = .02; ///< and this part of how far it is in front of them: a turn of one degree moves it by 0.0175.
constexpr double MOST_APART = 40;   ///< But never more than this, in units of the desktop.

} // namespace

std::set<std::string> find_in_front(const Scene &scene, const Behind &wanted, const std::atomic<bool> *stop) {
    const Slice *const slice = scene.slice();
    const auto stopped = [stop] { return stop && stop->load(); };
    const auto eye_of = [&](const Placed &body) { return Eye(wanted.camera, wanted.size, slice, body.at); };

    // The part of the view that the selected bodies are in.
    Extent part;
    std::vector<const Placed *> selected;
    for (const std::string &id : wanted.selected) {
        const auto found = scene.bodies().find(id);
        if (found == scene.bodies().end())
            continue;
        selected.push_back(&found->second);
        const Extent mine = extent_of(found->second->bounds, eye_of(found->second));
        if (!mine.is_known)
            part = {0, 0, wanted.size.width, wanted.size.height, -ENDLESS, true};
        part = {std::min(part.left, mine.left), std::min(part.top, mine.top), std::max(part.right, mine.right),
                std::max(part.bottom, mine.bottom), 0, true};
    }
    part = {std::max(part.left, 0.0), std::max(part.top, 0.0), std::min(part.right, wanted.size.width),
            std::min(part.bottom, wanted.size.height), 0, true};
    if (selected.empty() || part.left > part.right || part.top > part.bottom)
        return {};

    constexpr double CELLS = 400;
    const double cell = std::max(1.0, std::max(part.right - part.left, part.bottom - part.top) / CELLS);
    const double room = wanted.before.empty() ? 2 * cell : MOST_APART * wanted.scale + 2 * cell;
    Cells cells(part, cell, room);
    std::vector<Seen> seen;
    for (const Placed *body : selected) {
        Eye eye = eye_of(*body);
        for (std::uint32_t t = 0; t < (*body)->triangles.size(); t += 3)
            cells.each(eye.see(corners_at(**body, t), seen), [&](std::size_t at, double key) {
                cells.take(at, key);
                return false;
            });
        for (const auto &piece : (*body)->segments)
            if (eye.see(std::array{vec(piece.from), vec(piece.to)}, seen).size() >= 2)
                cells.take_line(seen[0], seen[1]);
        if (stopped())
            return {};
    }
    if (cells.is_empty())
        return {};
    cells.count();
    cells.find_inner();
    if (!wanted.before.empty())
        cells.find_near();

    std::set<std::string> found;
    for (const auto &[id, body] : scene.bodies()) {
        if (wanted.selected.contains(id))
            continue;
        if (stopped())
            return {};
        Eye eye = eye_of(body);
        const bool was = wanted.before.contains(id);
        const auto hides = [&](std::size_t at, double key) {
            double behind = 0, apart = 0;
            if (was)
                std::tie(behind, apart) = cells.nearest(at);
            else if (const auto inner = cells.inner(at))
                behind = *inner;
            else
                return false;
            if (behind <= key)
                return false;
            const double depth = eye.depth_of(behind), gap = depth - eye.depth_of(key), pixel = eye.pixel(depth);
            return gap > 0.5 * pixel &&
                   apart <= std::min(UNITS_APART * wanted.scale + PART_OF_GAP * gap / pixel, MOST_APART * wanted.scale);
        };
        if (body->walk([&](const Bounds &box) { return cells.can_hide(extent_of(box, eye), was ? MOST_APART * wanted.scale : 0); },
                       [&](std::uint32_t t) { return cells.each(eye.see(corners_at(*body, t), seen), hides); }))
            found.insert(id);
    }
    return found;
}

} // namespace render
