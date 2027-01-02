/**
 * @file
 * The breadboards that a layout is being made on (R-ELEC-045): which holes are taken, covered by a part or passed over by a wire, and
 * which net each group of joined holes carries. Lengths are whole micrometres, so that every computer makes the same layout.
 */
#pragma once

#include "core/electronics/holes.h"
#include "core/electronics/layout.h"

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

namespace core::electronics::maker {

/** What a group of holes carries instead of the number of a net: nothing yet, or a pin that is on no net. */
inline constexpr int NO_NET = -1, LONE_PIN = -2;

/** The rows `a` to `j`. */
inline constexpr int ROWS = 10, ROWS_BELOW_GAP = 5;

/** How near a hole may be to a body before nothing goes in, in micrometres. */
inline constexpr int REACH = 300;

/** The ways from one hole to the next, in the order of Ground::beside. */
enum Way : int { to_left, to_right, to_top, to_bottom };
inline constexpr int WAYS = 4;
inline constexpr bool along_row(int way) { return way == to_left || way == to_right; }

struct Square {
    int left = 0, bottom = 0, right = 0, top = 0;
    [[nodiscard]] bool has(int x, int y, int reach) const { return x > left - reach && x < right + reach && y > bottom - reach && y < top + reach; }
    [[nodiscard]] bool meets(const Square &other) const { return left < other.right && other.left < right && bottom < other.top && other.bottom < top; }
    [[nodiscard]] Square moved(int x, int y) const { return {left + x, bottom + y, right + x, top + y}; }
};

/** Millimetres as whole micrometres. */
int micrometres(double length);

/** Where a hole is on its board. */
struct HolePlace {
    int board = 1, column = 0;
    int row = 0;       ///< From 0 for `a`; on a rail its place in RAILS.
    bool rail = false;
    int x = 0, y = 0;
};

/** A hole as it is now. */
struct HoleState {
    bool taken = false, covered = false;
    bool passed_along = false, passed_across = false; ///< A flat wire lies over it, along the row or across the rows.
    [[nodiscard]] bool is_open() const { return !taken && !covered && !passed_along && !passed_across; }
};

class Ground {
public:
    explicit Ground(Layout empty);

    Layout layout;
    Holes holes;
    std::vector<HolePlace> places;                 ///< By hole.
    std::vector<HoleState> states;                 ///< By hole.
    std::vector<std::array<int, WAYS>> beside;     ///< By hole, the next one each way; -1 when there is none or a part is between.
    std::vector<int> nets;                         ///< By group, the number of the net on it, NO_NET or LONE_PIN.
    std::vector<Square> bodies;

    /** The number of the hole in a row, from 0, of a board; -1 when there is none. */
    [[nodiscard]] int hole(int board, int row, int column) const;
    [[nodiscard]] std::size_t group(int hole) const { return holes.all[std::size_t(hole)].group; }
    /** How many holes of a group something can still go into. */
    [[nodiscard]] int open_in(std::size_t group) const;
    [[nodiscard]] int top_of_board(int board) const;
    [[nodiscard]] int bottom_of_board(int board) const;
    /** Puts the body of a part down. */
    void cover(const Square &body);

private:
    void find_beside();
    std::vector<int> m_numbers; ///< By board, row and column.
};

} // namespace core::electronics::maker
