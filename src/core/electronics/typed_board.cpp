#include "core/electronics/typed_board.h"

#include "core/electronics/board.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;

constexpr double SAME = 1e-6;
constexpr std::size_t MOST = 200; ///< Holes or ports that a board may have.

double number(const json::Object &from, std::string_view name, double otherwise = 0) {
    const auto found = from.find(name);
    const auto *value = found == from.end() ? nullptr : found->second.as<double>();
    return value ? *value : otherwise;
}

std::string text(const json::Object &from, std::string_view name) {
    const auto found = from.find(name);
    const auto *value = found == from.end() ? nullptr : found->second.as<std::string>();
    return value ? *value : std::string();
}

const json::Array *list(const json::Object &from, std::string_view name) {
    const auto found = from.find(name);
    return found == from.end() ? nullptr : found->second.as<json::Array>();
}

/** The holes from the lower left corner: those with a place of their own, else four around the middle. */
std::vector<library::Bore> holes_from(const json::Object &params, double length, double width) {
    std::vector<library::Bore> holes;
    if (const auto *own = list(params, "holes")) {
        for (const auto &one : *own)
            if (const auto *hole = one.as<json::Object>())
                holes.push_back({{number(*hole, "x"), number(*hole, "y")}, number(*hole, "diameter", number(params, "hole"))});
        return holes;
    }
    const double size = number(params, "hole"), across = number(params, "across"), along = number(params, "along");
    if (size > 0 && across > 0 && along > 0)
        for (const double y : {-along / 2, along / 2})
            for (const double x : {-across / 2, across / 2})
                holes.push_back({{length / 2 + x, width / 2 + y}, size});
    return holes;
}

/** An edge: where it begins, the way that the distance along it counts, and the way out. */
struct Edge {
    Point2 from, along, out;
    double length = 0;
};

std::optional<Edge> edge_named(std::string_view name, double length, double width) {
    if (name == "front")
        return Edge{{-length / 2, -width / 2}, {1, 0}, {0, -1}, length};
    if (name == "back")
        return Edge{{-length / 2, width / 2}, {1, 0}, {0, 1}, length};
    if (name == "left")
        return Edge{{-length / 2, -width / 2}, {0, 1}, {-1, 0}, width};
    if (name == "right")
        return Edge{{length / 2, -width / 2}, {0, 1}, {1, 0}, width};
    return std::nullopt;
}

/** Whether the name that a member gave a port says that a card goes into it: a word `SD`, `microSD` or `card`. */
bool names_card(std::string_view name) {
    std::string word;
    for (std::size_t i = 0; i <= name.size(); ++i) {
        const auto letter = i < name.size() ? static_cast<unsigned char>(name[i]) : ' ';
        if (std::isalpha(letter)) {
            word += static_cast<char>(std::tolower(letter));
            continue;
        }
        if (word == "sd" || word == "microsd" || word == "card" || word == "tf")
            return true;
        word.clear();
    }
    return false;
}

Refusal not_valid(std::string reason) { return {std::move(reason)}; }

std::optional<Refusal> take_ports(TypedBoard &board, const json::Object &params, Units units) {
    const auto *own = list(params, "ports");
    if (!own)
        return std::nullopt;
    if (own->size() > MOST)
        return not_valid("A board has at most " + std::to_string(MOST) + " ports.");
    for (const auto &one : *own) {
        const auto *port = one.as<json::Object>();
        const auto edge = port ? edge_named(text(*port, "edge"), board.length, board.width) : std::nullopt;
        const auto name = port ? text(*port, "name") : std::string();
        const auto called = name.empty() ? "Port " + std::to_string(board.ports.size() + 1) : name;
        if (!edge)
            return not_valid(called + " needs an edge of the board: front, back, left or right.");
        const double at = number(*port, "distance"), wide = number(*port, "width"), high = number(*port, "height"), above = number(*port, "above");
        if (!(wide > 0) || !(high > 0))
            return not_valid(called + " needs a width and a height of more than 0.");
        if (at < -SAME || at > edge->length + SAME)
            return not_valid(called + " is not on its edge: its middle is at " + stock::length_text(at, units) + ", and the edge is " +
                             stock::length_text(edge->length, units) + " long.");
        board.ports.push_back({.name = called,
                               .at = {edge->from.x + at * edge->along.x, edge->from.y + at * edge->along.y},
                               .direction = edge->out,
                               .width = wide,
                               .height = high,
                               .up = board.thickness + above + high / 2,
                               .card = names_card(called)});
    }
    return std::nullopt;
}

} // namespace

std::vector<Point2> TypedBoard::outline() const {
    return {{-length / 2, -width / 2}, {length / 2, -width / 2}, {length / 2, width / 2}, {-length / 2, width / 2}};
}

std::variant<TypedBoard, Refusal> typed_board(const json::Object &params, Units units) {
    TypedBoard board{.length = number(params, "length"),
                     .width = number(params, "width"),
                     .thickness = number(params, "thickness", BOARD_THICKNESS),
                     .above = number(params, "above"),
                     .below = number(params, "below"),
                     .holes = {},
                     .ports = {}};
    if (!(board.length > 0) || !(board.width > 0) || !(board.thickness > 0))
        return not_valid("The length, the width and the thickness of a board are more than 0.");
    if (board.above < 0 || board.below < 0)
        return not_valid("The parts of a board reach 0 or more above and below it.");
    board.holes = holes_from(params, board.length, board.width);
    if (board.holes.size() > MOST)
        return not_valid("A board has at most " + std::to_string(MOST) + " holes.");
    for (std::size_t i = 0; i < board.holes.size(); ++i) {
        auto &[at, size] = board.holes[i];
        const auto called = "Hole " + std::to_string(i + 1);
        if (!(size > 0))
            return not_valid(called + " needs a diameter of more than 0.");
        const double r = size / 2;
        if (at.x - r < -SAME || at.y - r < -SAME || at.x + r > board.length + SAME || at.y + r > board.width + SAME)
            return not_valid(called + " is outside the board: its middle is " + stock::length_text(at.x, units) + " from the left edge and " +
                             stock::length_text(at.y, units) + " from the front edge, and it is " + stock::length_text(size, units) + " wide.");
        at = {at.x - board.length / 2, at.y - board.width / 2};
    }
    if (auto refused = take_ports(board, params, units))
        return std::move(*refused);
    return board;
}

std::variant<BoardForm, Refusal> form_of(const TypedBoard &board, const std::string &name) {
    std::vector<BoardHole> holes;
    for (std::size_t i = 0; i < board.holes.size(); ++i)
        holes.push_back({"hole-" + std::to_string(i + 1), board.holes[i].at, board.holes[i].size});
    auto made = typed_form(board.length, board.width, 0, board.thickness, holes);
    if (auto *form = std::get_if<BoardForm>(&made)) {
        FormBody body{.part = "board", .name = name, .outline = board.outline(), .at = {}, .height = board.above, .ports = {}};
        for (const auto &port : board.ports)
            body.ports.push_back({port.name, port.at, port.direction, port.width, port.height, port.up, port.card});
        form->bodies.push_back(std::move(body));
    }
    return made;
}

} // namespace core::electronics
