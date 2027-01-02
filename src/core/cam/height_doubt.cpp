#include "core/cam/height_doubt.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

/** With more of them than this nobody can tell which are wrong: then all have to be looked at. */
constexpr std::size_t MOST_SORTED_OUT = 24;
constexpr double SAME = 1e-9;

using Heights = std::vector<std::optional<double>>;

class Grid {
  public:
    Grid(const Heights &heights, int columns, int rows) : heights_(heights), columns_(columns), rows_(rows) {}

    /** How far a point is from what most of its neighbours suggest: those beside it, those in line with it and those of each cell. */
    std::optional<double> off(std::size_t point) const {
        const int c = static_cast<int>(point) % columns_, r = static_cast<int>(point) / columns_;
        const auto here = at(c, r);
        if (!here)
            return {};
        std::vector<double> all;
        const auto add = [&](const std::optional<double> &a, double times, const std::optional<double> &b, double of_b, const std::optional<double> &d) {
            if (a && b && d)
                all.push_back(*here - (*a * times + *b * of_b + *d));
        };
        for (const auto &[x, y] : std::array<std::pair<int, int>, 2>{{{1, 0}, {0, 1}}}) {
            add(at(c - x, r - y), 0.5, at(c + x, r + y), 0.5, 0.0);
            for (const int way : {-1, 1})
                add(at(c + way * x, r + way * y), 2, at(c + 2 * way * x, r + 2 * way * y), -1, 0.0);
        }
        for (const int x : {-1, 1})
            for (const int y : {-1, 1})
                add(at(c + x, r), 1, at(c + x, r + y), -1, at(c, r + y));
        if (all.empty())
            return {};
        std::ranges::sort(all, {}, [](double one) { return std::abs(one); });
        return all[(all.size() - 1) / 2];
    }
    std::vector<OddHeight> standing_out() const {
        std::vector<OddHeight> result;
        for (std::size_t i = 0; i < heights_.size(); ++i)
            if (const auto by = off(i); by && std::abs(*by) > STANDS_OUT + SAME)
                result.push_back({.point = i, .by = *by});
        return result;
    }

  private:
    std::optional<double> at(int column, int row) const {
        if (column < 0 || row < 0 || column >= columns_ || row >= rows_)
            return {};
        return heights_[static_cast<std::size_t>(row) * static_cast<std::size_t>(columns_) + static_cast<std::size_t>(column)];
    }

    const Heights &heights_;
    int columns_, rows_;
};

} // namespace

// A wrong height makes those beside it look wrong too. So the one without which the fewest stand out is taken away first, then the next.
std::vector<OddHeight> doubts_in(const Heights &heights, int columns, int rows) {
    if (columns < 1 || rows < 1 || heights.size() != static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows))
        return {};
    auto left = heights;
    const Grid grid(left, columns, rows);
    std::vector<OddHeight> result;
    for (auto found = grid.standing_out(); !found.empty(); found = grid.standing_out()) {
        if (found.size() > MOST_SORTED_OUT) {
            result.insert(result.end(), found.begin(), found.end());
            break;
        }
        std::vector<OddHeight> worst;
        std::size_t fewest = 0;
        for (const auto &one : found) {
            const auto height = std::exchange(left[one.point], std::nullopt);
            const auto remain = grid.standing_out().size();
            left[one.point] = height;
            const double more = worst.empty() ? 0 : std::abs(one.by) - std::abs(worst.front().by);
            if (worst.empty() || remain < fewest || (remain == fewest && more > SAME)) {
                worst = {one};
                fewest = remain;
            } else if (remain == fewest && more >= -SAME) {
                worst.push_back(one); // nothing says which of them is the wrong one
            }
        }
        for (const auto &one : worst) {
            result.push_back(one);
            left[one.point].reset();
        }
    }
    std::ranges::sort(result, {}, &OddHeight::point);
    return result;
}

namespace {

/** The large steps between neighbours that no point explains which stands out. Of the two the one farther from the zero is asked about. */
std::vector<Question> steps_in(const Heights &heights, int columns, const std::vector<OddHeight> &odd) {
    std::vector<Question> result;
    const auto wide = static_cast<std::size_t>(columns);
    const auto look = [&](std::size_t a, std::size_t b) {
        if (b >= heights.size() || !heights[a] || !heights[b] || !(std::abs(*heights[a] - *heights[b]) > LARGE_STEP + SAME))
            return;
        if (std::ranges::any_of(odd, [&](const OddHeight &one) { return one.point == a || one.point == b; }))
            return;
        const bool first = std::abs(*heights[a]) > std::abs(*heights[b]) + SAME;
        const auto point = first ? a : b, other = first ? b : a;
        const double by = *heights[point] - *heights[other];
        const auto found = std::ranges::find(result, point, &Question::point);
        if (found == result.end())
            result.push_back({.about = Question::About::neighbour, .point = point, .by = by, .other = other});
        else if (std::abs(by) > std::abs(found->by) + SAME)
            *found = {.about = Question::About::neighbour, .point = point, .by = by, .other = other};
    };
    for (std::size_t i = 0; i < heights.size(); ++i) {
        if (i % wide + 1 < wide)
            look(i, i + 1);
        look(i, i + wide);
    }
    return result;
}

/** What is asked about the surface at the zero, or where the grid is nearest to it; nothing while a point for that is missing. */
std::optional<Question> zero_in(const Heights &heights, int columns, int rows, const cutting::Box &area) {
    const cutting::Point spot{std::clamp(0.0, area.low.x, area.high.x), std::clamp(0.0, area.low.y, area.high.y)};
    const auto cell = [](double way, double length, int count) {
        const double at = way / length * (count - 1);
        const int first = std::clamp(static_cast<int>(std::floor(at)), 0, count - 2);
        return std::pair(first, std::clamp(at - first, 0.0, 1.0));
    };
    const auto [column, right] = cell(spot.x - area.low.x, area.high.x - area.low.x, columns);
    const auto [row, back] = cell(spot.y - area.low.y, area.high.y - area.low.y, rows);
    Question result{.about = Question::About::whole, .away = std::hypot(spot.x, spot.y), .off_zero = true};
    double most = 0;
    for (const auto &[c, r, part] : {std::tuple{column, row, (1 - right) * (1 - back)}, {column + 1, row, right * (1 - back)}, {column, row + 1, (1 - right) * back}, {column + 1, row + 1, right * back}}) {
        if (part <= SAME)
            continue;
        const auto point = static_cast<std::size_t>(r) * static_cast<std::size_t>(columns) + static_cast<std::size_t>(c);
        if (!heights[point])
            return {};
        result.by += part * *heights[point];
        if (part > most) {
            most = part;
            result.point = point;
        }
    }
    const double gives = result.away > SAME ? std::min(OFF_ZERO + SLOPES * result.away, MOST_OFF_ZERO) : OFF_ZERO;
    return std::abs(result.by) > gives + SAME ? std::optional(result) : std::nullopt;
}

/** The farthest height of a complete grid when it is far from 0; one that is asked about by itself is named there. */
std::optional<std::size_t> farthest_in(const Heights &heights, const std::vector<Question> &asked) {
    std::optional<std::size_t> result;
    for (std::size_t i = 0; i < heights.size(); ++i) {
        if (!heights[i])
            return {};
        if (std::abs(*heights[i]) > (result ? std::abs(*heights[*result]) : FAR_OFF) + SAME && std::ranges::find(asked, i, &Question::point) == asked.end())
            result = i;
    }
    return result;
}

} // namespace

std::vector<Question> questions_in(const Heights &heights, int columns, int rows, const cutting::Box &area) {
    if (columns < 2 || rows < 2 || heights.size() != static_cast<std::size_t>(columns) * static_cast<std::size_t>(rows) || !(area.high.x > area.low.x) || !(area.high.y > area.low.y))
        return {};
    const auto odd = doubts_in(heights, columns, rows);
    auto result = steps_in(heights, columns, odd);
    for (const auto &one : odd)
        result.push_back({.about = Question::About::around, .point = one.point, .by = one.by});
    std::ranges::sort(result, {}, &Question::point);
    auto whole = zero_in(heights, columns, rows, area);
    if (const auto farthest = farthest_in(heights, result)) {
        if (!whole)
            whole = {.about = Question::About::whole, .point = *farthest, .by = *heights[*farthest]};
        whole->farthest = farthest;
    }
    if (whole)
        result.push_back(*whole);
    return result;
}

std::optional<Question> unit_in(const Heights &heights, const Heights &inches, bool machine_in_inches) {
    Question result{.about = Question::About::unit};
    for (std::size_t i = 0; i < heights.size(); ++i) {
        if (!heights[i])
            return {}; // once for all of them, not after each
        if ((i < inches.size() && inches[i].has_value()) == machine_in_inches)
            continue;
        ++result.count;
        if (std::abs(*heights[i]) > std::abs(result.by) + SAME) {
            result.by = *heights[i];
            result.point = i;
        }
    }
    return result.by == 0 ? std::nullopt : std::optional(result); // 0 is the same in each
}

} // namespace core::cam
