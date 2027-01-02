#include "core/electronics/breadboard_ground.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>

namespace core::electronics::maker {
namespace {

int number_in(std::string_view text) {
    int result = 0;
    for (const char sign : text)
        result = (result * 10) + (sign - '0');
    return result;
}

HolePlace place_of(const Hole &hole) {
    HolePlace place{.board = board_of(hole.name), .x = micrometres(hole.at.x), .y = micrometres(hole.at.y)};
    const auto name = on_its_board(hole.name);
    const auto digits = name.find_first_of("0123456789");
    place.column = number_in(name.substr(digits));
    if (const auto rail = std::ranges::find(RAILS, name.substr(0, digits)); rail != RAILS.end()) {
        place.rail = true;
        place.row = int(rail - RAILS.begin());
    } else
        place.row = name.front() - 'a';
    return place;
}

} // namespace

// Halves are rounded the same way on every computer, also when the last digit of the length differs.
int micrometres(double length) { return int(std::floor((length * 1000) + 0.501)); }

Ground::Ground(Layout empty) : layout(std::move(empty)), holes(holes_of(layout)), states(holes.all.size()), nets(holes.joined.size(), NO_NET) {
    m_numbers.assign(std::size_t(layout.boards) * ROWS * std::size_t(layout.columns + 1), -1);
    places.reserve(holes.all.size());
    for (const auto &hole : holes.all) {
        places.push_back(place_of(hole));
        if (const auto &place = places.back(); !place.rail)
            m_numbers[(((std::size_t(place.board - 1) * ROWS) + std::size_t(place.row)) * std::size_t(layout.columns + 1)) + std::size_t(place.column)] = int(places.size()) - 1;
    }
    find_beside();
}

int Ground::hole(int board, int row, int column) const {
    if (board < 1 || board > layout.boards || row < 0 || row >= ROWS || column < 1 || column > layout.columns)
        return -1;
    return m_numbers[(((std::size_t(board - 1) * ROWS) + std::size_t(row)) * std::size_t(layout.columns + 1)) + std::size_t(column)];
}

int Ground::open_in(std::size_t group) const {
    return int(std::ranges::count_if(holes.joined[group].holes, [&](std::size_t hole) { return states[hole].is_open(); }));
}

int Ground::top_of_board(int board) const {
    const int one = micrometres(holes.height - ((layout.boards - 1) * BOARD_STEP));
    return micrometres(holes.height / 2) - ((board - 1) * micrometres(BOARD_STEP)) + (one % 2);
}

int Ground::bottom_of_board(int board) const { return top_of_board(board) - micrometres(holes.height - ((layout.boards - 1) * BOARD_STEP)); }

void Ground::find_beside() {
    beside.assign(places.size(), {-1, -1, -1, -1});
    for (std::size_t at = 0; at < places.size(); ++at) {
        const auto &from = places[at];
        std::array<long, WAYS> nearest;
        nearest.fill(0);
        for (std::size_t other = 0; other < places.size(); ++other) {
            const auto &to = places[other];
            if (other == at || to.board != from.board)
                continue;
            const int right = to.x - from.x, up = to.y - from.y;
            const bool level = up == 0;
            if (!level && std::abs(right) > micrometres(PITCH) * 6 / 10)
                continue;
            const int way = level ? (right > 0 ? to_right : to_left) : (up > 0 ? to_top : to_bottom);
            const long away = (long(std::abs(up)) * 10) + std::abs(right);
            if (beside[at][std::size_t(way)] < 0 || away < nearest[std::size_t(way)]) {
                nearest[std::size_t(way)] = away;
                beside[at][std::size_t(way)] = int(other);
            }
        }
    }
}

void Ground::cover(const Square &body) {
    bodies.push_back(body);
    for (std::size_t at = 0; at < places.size(); ++at) {
        const auto &place = places[at];
        if (body.has(place.x, place.y, REACH))
            states[at].covered = true;
        for (auto &next : beside[at])
            if (next >= 0) {
                const auto &to = places[std::size_t(next)];
                // A wire does not run through the body between two holes, as it would in the gap.
                if (body.has((place.x + to.x) / 2, (place.y + to.y) / 2, REACH))
                    next = -1;
            }
    }
}

} // namespace core::electronics::maker
