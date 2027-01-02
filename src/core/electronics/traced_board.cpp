/**
 * @file
 * The arithmetic of a board from a photo. The ruler gives the scale that the trace is checked with, and the length that somebody measured on
 * the board itself gives the one that the board is made with, as a ruler beside a board is seldom at the same height as its face.
 */
#include "core/electronics/traced_board.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using json::Array;
using json::Object;
using json::Value;

constexpr double SQUARE_WITHIN = 2;      ///< Degrees that an edge may lean and still be meant level or upright (C3).
constexpr double TILTED_FROM = 0.03;     ///< How far the ruler and the typed length may be apart, as a part of the traced length (C5).
constexpr double SHORTEST_RULER = 20;    ///< Pixels: one pixel of a shorter line is more than that.
constexpr double SMALLEST_BOARD = 10;    ///< Pixels along either side.
constexpr double SAME = 1e-9;
constexpr std::size_t MOST = 200; ///< Holes or ports, as of a typed board.

/** A place on the photo with y up, as on the board. */
struct Spot {
    double x = 0, y = 0;
};

Spot operator-(const Spot &a, const Spot &b) { return {a.x - b.x, a.y - b.y}; }
double cross(const Spot &a, const Spot &b) { return a.x * b.y - a.y * b.x; }

std::optional<Spot> spot_in(const Value *value) {
    if (!value)
        return std::nullopt;
    return Spot{*value->member("x")->as<double>(), -*value->member("y")->as<double>()};
}

Value point(double x, double y) { return {Object{{"x", {x}}, {"y", {y}}}}; }

/** To a hundredth of a millimetre, which is less than a pixel of any photo of a board. */
double tidy(double length) { return std::round(length * 100) / 100 + 0.0; }

double number(const Value &from, const char *name) {
    const auto *value = from.member(name);
    return value ? *value->as<double>() : 0;
}

/** The traced outline as the rectangle that it is meant to be. */
struct Outline {
    double turn = 0; ///< By which the photo is turned back, in radians.
    double left = 0, right = 0, front = 0, back = 0;
    std::string problem;

    /** A place on the photo as the board lies once it is turned back. */
    Spot level(const Spot &at) const { return {at.x * std::cos(turn) + at.y * std::sin(turn), at.y * std::cos(turn) - at.x * std::sin(turn)}; }
    /** And back, in pixels of the photo with y down. */
    Value on_photo(double x, double y) const { return point(x * std::cos(turn) - y * std::sin(turn), -(x * std::sin(turn) + y * std::cos(turn))); }
};

/** The corners in the order front left, front right, back right, back left, whatever order they were clicked in. */
std::array<Spot, 4> in_order(std::vector<Spot> corners) {
    Spot middle;
    for (const auto &corner : corners) {
        middle.x += corner.x / 4;
        middle.y += corner.y / 4;
    }
    std::ranges::sort(corners, {}, [&](const Spot &corner) { return std::atan2(corner.y - middle.y, corner.x - middle.x); });
    std::ranges::rotate(corners, std::ranges::min_element(corners, {}, [](const Spot &corner) { return corner.x + corner.y; }));
    return {corners[0], corners[1], corners[2], corners[3]};
}

Outline outline_of(const std::array<Spot, 4> &corners) {
    Outline outline;
    for (std::size_t i = 0; i < 4; ++i)
        if (cross(corners[(i + 1) % 4] - corners[i], corners[(i + 2) % 4] - corners[(i + 1) % 4]) <= 0) {
            outline.problem = "The four corners do not go around a board. Put each on its own corner.";
            return outline;
        }
    std::array<double, 4> lean{}; // how far each edge is from level or upright, in degrees
    for (std::size_t i = 0; i < 4; ++i) {
        const auto way = corners[(i + 1) % 4] - corners[i];
        lean[i] = std::remainder(std::atan2(way.y, way.x) * 180 / std::numbers::pi - 90.0 * double(i), 360);
    }
    const auto is_square = [](double angle) { return std::abs(angle) <= SQUARE_WITHIN + SAME; };
    if (!std::ranges::all_of(lean, is_square)) { // perhaps the whole board is turned on the photo
        const double turned = (lean[0] + lean[1] + lean[2] + lean[3]) / 4;
        outline.turn = turned * std::numbers::pi / 180;
        constexpr std::array NAMES = {"front", "right", "back", "left"};
        for (std::size_t i = 0; i < 4; ++i)
            if (!is_square(lean[i] - turned)) {
                outline.problem = std::string("The corners are not square: the ") + NAMES[i] + " edge leans. Check them, or take the photo from straight above.";
                return outline;
            }
    }
    std::array<Spot, 4> at;
    std::ranges::transform(corners, at.begin(), [&](const Spot &corner) { return outline.level(corner); });
    outline.left = (at[0].x + at[3].x) / 2; // an edge is made exact about its middle (C3)
    outline.right = (at[1].x + at[2].x) / 2;
    outline.front = (at[0].y + at[1].y) / 2;
    outline.back = (at[2].y + at[3].y) / 2;
    if (outline.right - outline.left < SMALLEST_BOARD || outline.back - outline.front < SMALLEST_BOARD)
        outline.problem = "The outline is too small to measure by.";
    return outline;
}

/** The holes in mm from the front left corner. */
std::optional<std::string> take_holes(const Value &traced, const Outline &outline, double scale, Object &board) {
    const auto *given = traced.member("holes");
    Array holes;
    for (const auto &hole : given ? *given->as<Array>() : Array{}) {
        const auto at = outline.level(*spot_in(hole.member("at")));
        const double r = number(hole, "diameter") / 2;
        if (at.x - r < outline.left || at.x + r > outline.right || at.y - r < outline.front || at.y + r > outline.back)
            return "Hole " + std::to_string(holes.size() + 1) + " is not on the board.";
        holes.push_back({Object{{"x", {tidy((at.x - outline.left) * scale)}}, {"y", {tidy((at.y - outline.front) * scale)}}, {"diameter", {tidy(2 * r * scale)}}}});
    }
    if (!holes.empty())
        board.emplace("holes", Value{std::move(holes)});
    return std::nullopt;
}

/** The ports, each at the edge that is nearest to its middle. */
void take_ports(const Value &traced, const Outline &outline, double scale, Object &board) {
    const auto *given = traced.member("ports");
    Array ports;
    for (const auto &port : given ? *given->as<Array>() : Array{}) {
        const auto from = *spot_in(port.member("from")), to = *spot_in(port.member("to"));
        const auto middle = outline.level({(from.x + to.x) / 2, (from.y + to.y) / 2});
        const struct {
            const char *name;
            double away;
            bool is_level;
        } edges[] = {{"front", std::abs(middle.y - outline.front), true},
                     {"back", std::abs(middle.y - outline.back), true},
                     {"left", std::abs(middle.x - outline.left), false},
                     {"right", std::abs(middle.x - outline.right), false}};
        const auto &edge = *std::ranges::min_element(edges, {}, [](const auto &one) { return one.away; });
        const double along = edge.is_level ? std::clamp(middle.x, outline.left, outline.right) - outline.left : std::clamp(middle.y, outline.front, outline.back) - outline.front;
        const double wide = edge.is_level ? std::abs(to.x - from.x) : std::abs(to.y - from.y);
        ports.push_back({Object{{"edge", {std::string(edge.name)}}, {"distance", {tidy(along * scale)}}, {"width", {std::max(tidy(wide * scale), 0.01)}}}});
    }
    if (!ports.empty())
        board.emplace("ports", Value{std::move(ports)});
}

} // namespace

Value traced_board(const Value &traced) {
    Object answer;
    const auto wrong = [&](std::string why) {
        answer.emplace("problem", Value{std::move(why)});
        return Value{std::move(answer)};
    };
    const auto needs = [&](const char *what) {
        answer.emplace("missing", Value{std::string(what)});
        return Value{std::move(answer)};
    };
    const auto is_there = [&](const char *name) { return traced.member(name) && !traced.member(name)->as<Array>()->empty(); };
    const auto *ruler = traced.member("ruler");
    const auto from = spot_in(ruler ? ruler->member("from") : nullptr), to = spot_in(ruler ? ruler->member("to") : nullptr);
    if (!from || !to) // C2: nothing is traced before there is a scale
        return is_there("corners") || is_there("holes") || is_there("ports") ? wrong("Mark the ruler first.") : needs("ruler");
    const double long_line = std::hypot(to->x - from->x, to->y - from->y), length = number(*ruler, "length");
    if (long_line < SHORTEST_RULER)
        return wrong("The line on the ruler is too short to measure by.");
    if (length <= 0)
        return needs("rulerLength");
    const double by_ruler = length / long_line;
    answer.emplace("scale", Value{by_ruler});

    for (const char *what : {"holes", "ports"})
        if (is_there(what) && traced.member(what)->as<Array>()->size() > MOST)
            return wrong("A board has at most " + std::to_string(MOST) + " " + what + ".");
    std::vector<Spot> corners;
    if (is_there("corners"))
        for (const auto &corner : *traced.member("corners")->as<Array>())
            corners.push_back(*spot_in(&corner));
    if (corners.size() > 4)
        return wrong("A board has four corners.");
    if (corners.size() < 4)
        return needs("corners");
    const auto outline = outline_of(in_order(corners));
    if (!outline.problem.empty())
        return wrong(outline.problem);
    answer.emplace("outline", Value{Array{outline.on_photo(outline.left, outline.front), outline.on_photo(outline.right, outline.front),
                                          outline.on_photo(outline.right, outline.back), outline.on_photo(outline.left, outline.back)}});
    const double across = outline.right - outline.left, traced_length = across * by_ruler, true_length = number(traced, "trueLength");
    answer.emplace("traced", Value{tidy(traced_length)});
    Object board;
    const double scale = true_length > 0 ? true_length / across : by_ruler;
    if (auto why = take_holes(traced, outline, scale, board))
        return wrong(std::move(*why));
    if (true_length <= 0)
        return needs("trueLength");
    take_ports(traced, outline, scale, board);
    board.emplace("length", Value{true_length}); // C4: exactly as typed
    board.emplace("width", Value{tidy((outline.back - outline.front) * scale)});
    answer.emplace("tilted", Value{std::abs(true_length / traced_length - 1) > TILTED_FROM});
    answer.emplace("board", Value{std::move(board)});
    return needs("");
}

} // namespace core::electronics
