/**
 * What the operations of a setup leave standing that they should have taken away, and how large holes and floors came out: read off the cells
 * after the last move of the setup (R-CAM-020 C2, C3; SCR-CAM-03 E6).
 */
#include "core/cam/run_time.h"
#include "core/cam/simulation.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <map>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** From this change of direction on two edges make a corner that a round bit cannot get into, in radians. */
constexpr double BENDS = 0.05;

/** Two edges face each other when the one across is not farther off its place than this share of half the width: 30 degrees, as `engrave` has it. */
constexpr double FACES = 0.52;

/** An inside corner of a room, and how far from it something may stay that a round bit cannot get to. */
struct Corner {
    Point at;
    double reach = 0;

    bool holds(Point p) const { return cutting::apart(at, p) < reach; }
};

/** The inside corners of a shape, for a cut that is round with this radius. The room lies on the left of its edges, so there they turn left. */
std::vector<Corner> corners_of(const Wanted &wanted, double radius) {
    constexpr double SPARE = 0.2;
    std::vector<Corner> result;
    for (const auto &whole : wanted.rings) {
        Ring ring;
        std::ranges::copy_if(whole, std::back_inserter(ring), [](const cutting::Piece &one) { return length_of(one) > 1e-6; });
        for (std::size_t i = 0; i < ring.size(); ++i) {
            const auto in = cutting::unit(cutting::heading(ring[i], 1)), out = cutting::unit(cutting::heading(ring[(i + 1) % ring.size()], 0));
            const double turn = std::atan2(cutting::cross(in, out), cutting::dot(in, out));
            if (turn > BENDS)
                result.push_back({ring[i].to, radius / std::max(std::cos(turn / 2), 0.02) + SPARE});
        }
    }
    return result;
}

bool any_holds(const std::vector<Corner> &corners, Point at) {
    return std::ranges::any_of(corners, [&](const Corner &one) { return one.holds(at); });
}

class Leftover {
  public:
    Leftover(Simulation &result, const Program &program, std::size_t setup, const Stock &stock, PartHeights &part)
        : result_(result), program_(program), number_(setup), setup_(program.setups[setup]), stock_(stock), side_(stock.side(Lying(setup_.frame).side())), part_(part), lying_(setup_.frame) {}

    void look() {
        for (std::size_t i = 0; i < setup_.operations.size(); ++i) {
            const auto &operation = setup_.operations[i];
            const BitShape bit(operation.bit);
            places_.clear();
            for (const auto &one : operation.path.wanted)
                switch (one.kind) {
                case Wanted::Kind::room:
                    room(operation, bit, one);
                    break;
                case Wanted::Kind::contour:
                    contour(bit, one);
                    break;
                case Wanted::Kind::hole:
                    hole(bit, one);
                    break;
                case Wanted::Kind::lines:
                    lines(operation, bit, one);
                    break;
                case Wanted::Kind::strip:
                    break; // too narrow for the cells; check_copper() measures the moves
                }
            const auto last = std::ranges::find_if(result_.steps.rbegin(), result_.steps.rend(), [&](const Step &step) { return step.setup == number_ && step.operation == i; });
            if (last == result_.steps.rend())
                continue;
            for (const auto &[tile, place] : places_)
                add_place(result_.findings, {.kind = Trouble::uncut, .setup = number_, .operation = i, .move = last->number, .moment = last->end, .at = place.at, .around = place.around, .size = place.size});
        }
        for (const auto &hole : setup_.measured)
            measure(hole);
    }

  private:
    struct Place {
        double size = 0;
        kernel::Vec3 at;
        Box around = {{1e300, 1e300, 1e300}, {-1e300, -1e300, -1e300}};
    };

    /** Takes in what stands more than `may` over the height that was asked for. */
    void check(int column, int row, double asked, double may = DEEP) {
        const double left = std::min(side_.at(column, row) - asked, stock_.thickness(column, row));
        if (left <= may)
            return;
        const auto middle = side_.grid().middle(column, row);
        const double height = side_.at(column, row);
        const kernel::Vec3 at{middle.x, middle.y, lying_.side() == Face::top ? height : -height};
        auto &place = places_[{column / Heights::SIDE, row / Heights::SIDE}];
        widen(place.around, at);
        if (left > place.size) {
            place.size = left;
            place.at = at;
        }
    }

    /** All cells over a box of the setup. */
    template <typename Each> void over(const cutting::Box &box, const Each &each) const {
        const auto &grid = side_.grid();
        const auto one = lying_.plan(box.low), other = lying_.plan(box.high);
        const int first = std::max(0, grid.column_at(std::min(one.x, other.x))), last = std::min(grid.columns - 1, grid.column_at(std::max(one.x, other.x)));
        for (int row = std::max(0, grid.row_at(std::min(one.y, other.y))); row <= std::min(grid.rows - 1, grid.row_at(std::max(one.y, other.y))); ++row)
            for (int column = first; column <= last; ++column)
                each(column, row, lying_.place(grid.middle(column, row)));
    }

    // trace: R-CAM-020.C2, R-CAM-020.C3
    void room(const Planned &operation, const BitShape &bit, const Wanted &wanted) {
        const Space room(wanted.rings);
        const auto ways = room.inset(bit.radius());
        const Space reached(ways.value_or(std::vector<Ring>{}));
        auto corners = corners_of(wanted, bit.radius());
        for (const auto &one : operation.path.unreached)
            if (one.corner)
                corners.push_back({one.at, 2 * bit.radius() + 1});
        const bool open = std::ranges::any_of(wanted.rings, [](const Ring &ring) { return std::ranges::any_of(ring, [](const cutting::Piece &one) { return one.source == OPEN; }); });
        const double floor = lying_.height(wanted.z);
        bool rounded = false;
        cutting::Box box;
        for (const auto &ring : wanted.rings)
            box.add(box_of(ring));
        over(box, [&](int column, int row, Point at) {
            if (side_.at(column, row) - floor <= DEEP || stock_.thickness(column, row) <= DEEP || !room.holds(at))
                return;
            const double wall = room.nearest(at).distance;
            if (wall < DEEP)
                return;
            // Where the bit gets to, nothing may stay. Elsewhere a corner is round, and all else is too narrow.
            const bool gets_there = !ways || reached.holds(at) || (!ways->empty() && reached.nearest(at).distance < bit.radius() - DEEP / 2);
            // Beside the part a room that is open there has a strip for the bit to run out into; nobody asked to clear all of it.
            if (!gets_there && open && part_.at(lying_.side(), column, row) <= NO_PART)
                return;
            if (!gets_there && any_holds(corners, at)) {
                rounded = true;
                return;
            }
            check(column, row, floor + bit.rise(std::max(0.0, bit.radius() - wall)));
        });
        for (const auto &one : operation.path.unreached)
            if (const auto plan = lying_.plan(one.at); !one.corner && side_.grid().holds(side_.grid().column_at(plan.x), side_.grid().row_at(plan.y)))
                check(side_.grid().column_at(plan.x), side_.grid().row_at(plan.y), floor);
        if (rounded)
            result_.notes.push_back({.setup = setup_.id, .operation = operation.id, .text = "Inside corners stay round, for the bit is " + stock::length_text(2 * bit.radius(), program_.units) + " wide."});
        measure_floor(operation, wanted, room, reached);
    }

    void contour(const BitShape &bit, const Wanted &wanted) {
        const double floor = lying_.height(wanted.z);
        for (std::size_t i = 0; i < wanted.rings.size(); ++i) {
            const auto &ring = wanted.rings[i];
            const auto *tabs = i < wanted.tabs.size() && !wanted.tabs[i].all.empty() ? &wanted.tabs[i] : nullptr;
            const double lap = length_of(ring);
            const auto on_tab = [&](Point plan) {
                const double place = place_on(ring, lying_.place(plan));
                return tabs && std::ranges::any_of(tabs->all, [&](const Tab &tab) { return std::ranges::any_of(std::array{place - lap, place, place + lap}, [&](double at) { return at >= tab.from && at <= tab.to; }); });
            };
            for (const auto &piece : ring)
                for (const auto &stroke : strokes_of(lying_, piece.from, wanted.z, {.to = piece.to, .z = wanted.z, .sweep = piece.sweep, .centre = piece.centre}))
                    visit(side_.grid(), stroke, bit.radius() - DEEP, true, [&](int column, int row, double distance, double) {
                        const double asked = floor + bit.rise(distance);
                        if (side_.at(column, row) - asked > DEEP)
                            check(column, row, on_tab(side_.grid().middle(column, row)) ? std::max(asked, lying_.height(tabs->top)) : asked);
                    });
        }
    }

    void hole(const BitShape &bit, const Wanted &wanted) {
        const Point rim{wanted.radius, wanted.radius};
        over({.low = wanted.at - rim, .high = wanted.at + rim}, [&](int column, int row, Point at) {
            const double out = cutting::apart(at, wanted.at);
            // Beside a slope a cell is judged by how thick the layer is, not by how high.
            if (out < wanted.radius - DEEP)
                check(column, row, lying_.height(wanted.z) + bit.rise(out), DEEP * std::hypot(1, bit.slope()));
        });
    }

    /** How far the edge of a shape is, and half of how wide the shape is there: the largest circle in it that touches the nearest place of the edge. */
    struct Width {
        double wall = 0, half = 0;
        bool faces = true; ///< An edge is across, too.
    };
    static Width width_at(const Space &room, Point at) {
        const auto edge = room.nearest(at);
        Width result{.wall = edge.distance, .half = edge.distance};
        if (edge.distance < 1e-6)
            return result;
        const Point in = (at - edge.at) * (1 / edge.distance);
        const auto free = [&](double radius) { return room.holds(edge.at + in * radius) && room.nearest(edge.at + in * radius).distance > radius - 1e-3; };
        double most = 2 * result.half;
        for (; most < 100 && free(most); most *= 2)
            result.half = most;
        while (most - result.half > 0.01) {
            const double middle = (result.half + most) / 2;
            (free(middle) ? result.half : most) = middle;
        }
        result.faces = room.nearest(edge.at + in * (2 * result.half)).distance < result.half * FACES;
        return result;
    }

    /** Whether a line bends, ends or meets another here or just beside: it has no edge across, and `engrave` has no way of its own there. */
    static bool bends(const Space &room, Point at, const Width &here, double half) {
        if (here.half > half + DEEP)
            return false;
        constexpr int AROUND = 8;
        bool found = !here.faces;
        for (int i = 0; i < AROUND && !found; ++i) {
            const double angle = 2 * std::numbers::pi * i / AROUND;
            const Point beside = at + Point{std::cos(angle), std::sin(angle)} * (here.half / 2);
            if (room.holds(beside)) {
                const auto there = width_at(room, beside);
                found = !there.faces && there.wall > DEEP;
            }
        }
        return found;
    }

    void lines(const Planned &operation, const BitShape &bit, const Wanted &wanted) {
        const Space room(wanted.rings);
        // A line is drawn along its middle, so its ends are round. A carved shape is cut into its corners.
        const bool drawn = operation.type == "engrave";
        const double half = (wanted.surface - wanted.z) / bit.slope() + bit.tip(); // of the width of a line
        const auto corners = corners_of(wanted, drawn ? half : 0);
        bool rounded = false, ridge = false;
        cutting::Box box;
        for (const auto &ring : wanted.rings)
            box.add(box_of(ring));
        over(box, [&](int column, int row, Point at) {
            if (side_.at(column, row) <= lying_.height(wanted.z) + DEEP || !room.holds(at))
                return;
            double may = DEEP * std::hypot(1, bit.slope());
            const double wall = room.nearest(at).distance;
            if (wall < DEEP || side_.at(column, row) <= lying_.height(std::max(wanted.z, wanted.surface - wall * bit.slope())) + may)
                return;
            const auto here = width_at(room, at);
            const double widest = here.half;
            if (any_holds(corners, at) || (drawn && bends(room, at, here, half))) {
                rounded = rounded || drawn;
                return;
            }
            double deep = std::min(wall, widest - bit.tip());
            // Where a shape is wider than its line, both of its edges are drawn, and between them is a ridge. Where lines meet it is less even.
            if (drawn && widest > half + DEEP) {
                deep = std::min(deep, 2 * half - wall);
                may += (widest - half) * bit.slope();
                ridge = true;
            }
            check(column, row, lying_.height(std::max(wanted.z, wanted.surface - std::max(0.0, deep) * bit.slope())), may);
        });
        if (rounded)
            result_.notes.push_back({.setup = setup_.id, .operation = operation.id, .text = "The ends and corners of the lines are round, for the bit follows their middle."});
        if (ridge)
            result_.notes.push_back({.setup = setup_.id, .operation = operation.id, .text = "Where the shape is wider than the line, as where two lines meet, the bit draws both of its edges, and a ridge stays between them."});
    }

    /** How wide a hole is: the mean of the ways from its middle to its wall. */
    void measure(const Measured &hole) {
        constexpr int WAYS = 64;
        constexpr double STEP = 0.01;
        const auto &grid = side_.grid();
        const auto middle = lying_.plan(hole.at);
        const double level = lying_.height(hole.level), most = hole.asked / 2 + 2;
        double sum = 0;
        int count = 0;
        for (int i = 0; i < WAYS; ++i) {
            const double angle = 2 * std::numbers::pi * i / WAYS;
            double out = 0;
            for (; out < most; out += STEP) {
                const int column = grid.column_at(middle.x + out * std::cos(angle)), row = grid.row_at(middle.y + out * std::sin(angle));
                if (grid.holds(column, row) && side_.at(column, row) > level && stock_.thickness(column, row) > 0)
                    break;
            }
            if (out < most) {
                sum += out;
                ++count;
            }
        }
        if (count < WAYS / 2)
            return; // it runs into something else, so it has no width
        add(hole.name, 2 * sum / count, hole.asked);
    }

    /** The depth of a floor below the top of the part, at its worst place that the bit gets to. */
    void measure_floor(const Planned &operation, const Wanted &wanted, const Space &room, const Space &reached) {
        std::map<float, int> floors;
        std::vector<std::array<int, 2>> cells;
        cutting::Box box;
        for (const auto &ring : wanted.rings)
            box.add(box_of(ring));
        over(box, [&](int column, int row, Point at) {
            if (column % 4 || row % 4 || !(reached.holds(at) && room.holds(at)))
                return;
            if (const float height = part_.at(lying_.side(), column, row); height > NO_PART) {
                ++floors[std::round(height * 100) / 100];
                cells.push_back({column, row});
            }
        });
        if (floors.empty())
            return;
        const float asked = std::ranges::max_element(floors, {}, [](const auto &one) { return one.second; })->first;
        const double top = lying_.side() == Face::top ? highest_ : lowest_;
        if (top - asked < DEEP)
            return;
        double worst = asked;
        for (const auto &[column, row] : cells)
            if (std::abs(part_.at(lying_.side(), column, row) - asked) < 0.02)
                if (const double now = side_.at(column, row); std::abs(now - asked) > std::abs(worst - asked))
                    worst = now;
        add(operation.name + ", depth", top - worst, top - asked);
    }

    void add(std::string name, double reached, double asked) {
        const Finished one{.setup = setup_.id, .name = std::move(name), .reached = reached, .asked = asked, .off = std::abs(reached - asked) > DEEP};
        // A floor that two operations cut one after the other is measured once, after both.
        const auto same = std::ranges::find_if(result_.finished, [&](const Finished &other) { return other.setup == one.setup && other.name == one.name && std::abs(other.asked - one.asked) < 1e-6; });
        if (same == result_.finished.end())
            result_.finished.push_back(one);
        else if (std::abs(one.reached - one.asked) > std::abs(same->reached - same->asked))
            *same = one;
    }

    Simulation &result_;
    const Program &program_;
    std::size_t number_;
    const PlannedSetup &setup_;
    const Stock &stock_;
    const Heights &side_;
    PartHeights &part_;
    Lying lying_;
    /** Of the part, counted outwards on each side. */
    double highest_ = std::ranges::max(program_.part.points, {}, [](const auto &one) { return one.position.z; }).position.z;
    double lowest_ = -std::ranges::min(program_.part.points, {}, [](const auto &one) { return one.position.z; }).position.z;
    std::map<std::pair<int, int>, Place> places_;
};

} // namespace

void find_uncut(Simulation &result, const Program &program, std::size_t setup, const Stock &stock, PartHeights &part) { Leftover(result, program, setup, stock, part).look(); }

} // namespace core::cam
