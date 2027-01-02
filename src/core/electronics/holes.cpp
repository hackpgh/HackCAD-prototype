#include "core/electronics/holes.h"

#include "core/electronics/links.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;

constexpr double GAP = 7.62;     ///< Between the rows e and f (R-ELEC-003 C3).
constexpr int HALF = 5;          ///< Rows on each side of the gap.
constexpr int RAIL_GROUP = 5;    ///< Holes of a rail before a place without one.
constexpr double INNER_ROW = GAP / 2, OUTER_ROW = INNER_ROW + (HALF - 1) * PITCH;

/**
 * A board as it is sold, from the data sheets of BusBoard Prototype Systems (BB830 and BB400 Rev 7, BB170 and SB400 Rev 4.00, checked
 * 2026-12-28). The BB830 has no dimensions on its sheet: its size and the place of its rails are measured in the drawing there. Its
 * four rails run the whole length; other makers break them in the middle.
 */
struct Pattern {
    std::string_view type;
    double width, height;  ///< Of the board, in mm; the width of a bus-pattern board is that beyond its first and last column.
    double rail;           ///< From the outer row to the first rail; 0 without rails.
    double first;          ///< The column at which a rail begins.
    int rail_holes;        ///< 0 for one at every column.
};
constexpr std::array PATTERNS{Pattern{"breadboard-full", 165.1, 52.7, 6.6, 3, 50}, Pattern{"breadboard-half", 84, 54.3, 6.35, 1.5, 25},
                              Pattern{"breadboard-mini", 45.7, 35.6, 0, 0, 0}, Pattern{"buspattern", 2.54, 48, 6.35, 1, 0}};

const Pattern *pattern_of(std::string_view type) {
    const auto found = std::ranges::find(PATTERNS, type, &Pattern::type);
    return found == PATTERNS.end() ? nullptr : &*found;
}

/** Fills in the holes of a board, run by run. */
class Builder {
public:
    explicit Builder(const Layout &layout) : m_layout(layout) {}

    Holes build() {
        if (const auto *pattern = pattern_of(m_layout.type))
            rows_and_rails(*pattern);
        else
            field();
        bridge();
        return std::move(m_holes);
    }

private:
    [[nodiscard]] double across(double column) const { return (column - (m_layout.columns + 1) / 2.0) * PITCH; }

    void begin(Run run) { m_holes.joined.push_back({.runs = {std::move(run)}, .holes = {}}); }

    void add(std::string name, Point2 at) {
        const auto place = m_holes.all.size();
        m_holes.joined.back().holes.push_back(place);
        m_holes.places.emplace(name, place);
        m_holes.all.push_back({.name = std::move(name), .at = at, .group = m_holes.joined.size() - 1});
    }

    /** One board below the other, the first on top. */
    void rows_and_rails(const Pattern &pattern) {
        m_holes.width = pattern.width + (m_layout.type == "buspattern" ? (m_layout.columns - 1) * PITCH : 0);
        m_holes.height = pattern.height + ((m_layout.boards - 1) * BOARD_STEP);
        for (int board = 1; board <= m_layout.boards; ++board)
            one_board(pattern, board, ((m_layout.boards + 1) / 2.0 - board) * BOARD_STEP);
    }

    void one_board(const Pattern &pattern, int board, double middle) {
        for (int column = 1; column <= m_layout.columns; ++column)
            for (const int half : {0, 1}) {
                const int first = half * HALF;
                begin({.kind = "column", .rail = {}, .column = column, .last_column = column, .row = row_name(first), .last_row = row_name(first + HALF - 1), .board = board});
                for (int row = first; row < first + HALF; ++row)
                    add(on_board_number(board, row_name(row) + std::to_string(column)), {across(column), middle + (half == 0 ? (row * PITCH) - OUTER_ROW : ((row - HALF) * PITCH) + INNER_ROW)});
            }
        if (pattern.rail == 0)
            return;
        const double inner = OUTER_ROW + pattern.rail, outer = inner + PITCH;
        const std::array<double, RAILS.size()> heights{outer, inner, -inner, -outer}; // as RAILS: red is the lower one of each pair
        const int count = pattern.rail_holes == 0 ? m_layout.columns : pattern.rail_holes;
        for (std::size_t rail = 0; rail < RAILS.size(); ++rail) {
            const auto name = on_board_number(board, RAILS[rail]);
            begin({.kind = "rail", .rail = name, .column = 1, .last_column = count, .row = {}, .last_row = {}, .board = board});
            for (int i = 0; i < count; ++i)
                add(name + std::to_string(i + 1), {across(pattern.first + i + (pattern.rail_holes == 0 ? 0 : i / RAIL_GROUP)), middle + heights[rail]});
        }
    }

    /** A perfboard or a stripboard: a plain field, with strips along the rows where there are any. */
    void field() {
        m_holes.width = m_layout.columns * PITCH;
        m_holes.height = m_layout.rows * PITCH;
        const bool strips = m_layout.type == "stripboard";
        for (int row = 0; row < m_layout.rows; ++row) {
            bool goes_on = false;
            for (int column = 1; column <= m_layout.columns; ++column) {
                auto name = row_name(row) + std::to_string(column);
                const bool cut = strips && std::ranges::find(m_layout.cuts, name) != m_layout.cuts.end();
                if (!goes_on || cut)
                    begin({.kind = strips && !cut ? "strip" : "pad", .rail = {}, .column = column, .last_column = column, .row = row_name(row), .last_row = row_name(row), .board = 1});
                m_holes.joined.back().runs.front().last_column = column;
                goes_on = strips && !cut;
                add(std::move(name), {across(column), ((m_layout.rows - 1) / 2.0 - row) * PITCH});
            }
        }
    }

    /** Joins the groups that solder bridges connect. */
    void bridge() {
        if (m_layout.bridges.empty())
            return;
        Sets sets(m_holes.joined.size());
        for (const auto &one : m_layout.bridges) {
            const auto *from = m_holes.named(one.from), *to = m_holes.named(one.to);
            if (!from || !to)
                continue;
            const auto a = sets.of(from->group), b = sets.of(to->group);
            sets.join(std::max(a, b), std::min(a, b)); // so that the first group of a set is the one that names it
        }
        std::vector<Joined> merged;
        std::vector<std::size_t> places(m_holes.joined.size());
        for (std::size_t group = 0; group < places.size(); ++group) {
            const auto first = sets.of(group);
            if (first == group) {
                places[group] = merged.size();
                merged.push_back(std::move(m_holes.joined[group]));
                continue;
            }
            auto &target = merged[places[first]];
            auto &moved = m_holes.joined[group];
            target.runs.insert(target.runs.end(), moved.runs.begin(), moved.runs.end());
            target.holes.insert(target.holes.end(), moved.holes.begin(), moved.holes.end());
        }
        for (std::size_t group = 0; group < merged.size(); ++group)
            for (const auto hole : merged[group].holes)
                m_holes.all[hole].group = group;
        m_holes.joined = std::move(merged);
    }

    const Layout &m_layout;
    Holes m_holes;
};

/** How many signs at the start of a name are the number of the board and its colon. */
std::size_t number_length(std::string_view hole) { return hole.size() > 2 && hole[1] == ':' && hole[0] >= '2' && hole[0] <= '9' ? 2 : 0; }

} // namespace

int board_of(std::string_view hole) { return number_length(hole) == 0 ? 1 : hole.front() - '0'; }

std::string_view on_its_board(std::string_view hole) { return hole.substr(number_length(hole)); }

std::string on_board_number(int board, std::string_view hole) { return (board == 1 ? std::string() : std::to_string(board) + ":") + std::string(hole); }

std::vector<std::string> rails_of(const Layout &layout) {
    std::vector<std::string> result;
    if (has_rails(layout.type))
        for (int board = 1; board <= layout.boards; ++board)
            for (const auto rail : RAILS)
                result.push_back(on_board_number(board, rail));
    return result;
}

std::string row_name(int row) {
    constexpr int letters = 26;
    const std::string last(1, char('a' + (row % letters)));
    return row < letters ? last : row_name((row / letters) - 1) + last;
}

const Hole *Holes::named(std::string_view name) const {
    const auto found = places.find(name);
    return found == places.end() ? nullptr : &all[found->second];
}

const Hole *Holes::nearest(Point2 at, double reach) const {
    const Hole *best = nullptr;
    for (const auto &hole : all)
        if (const double away = std::hypot(hole.at.x - at.x, hole.at.y - at.y); away < reach) {
            reach = away;
            best = &hole;
        }
    return best;
}

bool has_gap(std::string_view type) { return pattern_of(type) != nullptr; }

bool has_rails(std::string_view type) {
    const auto *pattern = pattern_of(type);
    return pattern && pattern->rail > 0;
}

bool has_underside(std::string_view type) { return type == "perfboard" || type == "stripboard" || type == "buspattern"; }

Holes holes_of(const Layout &layout) {
    if (!is_proto_board(layout.type) || layout.columns < 1 || layout.columns > MOST_PROTO || layout.rows > MOST_PROTO)
        return {};
    return Builder(layout).build();
}

std::string rail_of(std::string_view hole) {
    while (!hole.empty() && std::isdigit(static_cast<unsigned char>(hole.back())) != 0)
        hole.remove_suffix(1);
    return std::ranges::find(RAILS, on_its_board(hole)) == RAILS.end() ? std::string() : std::string(hole);
}

} // namespace core::electronics
