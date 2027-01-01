#include "core/electronics/board_shape.h"

#include "core/artwork/outlines.h"
#include "core/electronics/linked.h"
#include "core/eval/model_steps.h"
#include "core/sketch/args.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

/** Points for each round piece: with it a corner of 25 mm is off by less than 0.002 mm. */
constexpr int PER_CURVE = 128;

Refusal not_valid(const std::string &why) { return Refusal{"outline_not_valid: " + why}; }

} // namespace

Rim rim_of(kernel::Outline line, std::vector<std::string> names) {
    auto corners = artwork::points_of(line, PER_CURVE);
    return {std::move(line), std::move(names), std::move(corners)};
}

json::Value rim_json(const Rim &rim) {
    json::Array names;
    for (const auto &name : rim.names)
        names.push_back({name});
    return {json::Object{{"line", artwork::outlines_json(rim.line)}, {"names", {std::move(names)}}}};
}

std::optional<Rim> rim_from(const json::Value &value) {
    const auto *line = value.member("line");
    const auto *names = value.member("names") ? value.member("names")->as<json::Array>() : nullptr;
    auto read = line ? artwork::outline_from(*line) : std::nullopt;
    if (!read || !names || names->size() != read->size())
        return std::nullopt;
    std::vector<std::string> named;
    for (const auto &name : *names)
        named.push_back(name.as<std::string>() ? *name.as<std::string>() : std::string());
    return rim_of(std::move(*read), std::move(named));
}

double area_of(const BoardShape &shape) {
    double area = std::abs(artwork::area_of(shape.outer.line));
    for (const auto &hole : shape.cut_outs)
        area -= std::abs(artwork::area_of(hole.line));
    return area;
}

std::variant<BoardShape, Refusal> rectangle(double width, double height, double corner) {
    if (!(width > 0) || !(height > 0))
        return not_valid("The width and the height of a board are more than 0.");
    if (corner < 0 || corner > std::min(width, height) / 2 + 1e-9)
        return not_valid("The corner radius is at most half the shorter side of the board.");
    const double x = width / 2, y = height / 2, r = std::min(corner, std::min(x, y));
    kernel::Outline line;
    std::vector<std::string> names;
    // Counter-clockwise from the lower edge: each edge, then the corner after it.
    const std::vector<kernel::Point2> corners{{-x, -y}, {x, -y}, {x, y}, {-x, y}};
    const std::vector<kernel::Point2> ways{{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
    const double bulge = r * (1 - std::numbers::sqrt2 / 2);
    for (std::size_t i = 0; i < 4; ++i) {
        const auto &way = ways[i], &next = ways[(i + 1) % 4];
        const auto &from = corners[i], &to = corners[(i + 1) % 4];
        const kernel::Point2 start{from.x + way.x * r, from.y + way.y * r}, end{to.x - way.x * r, to.y - way.y * r};
        if (std::hypot(end.x - start.x, end.y - start.y) > 1e-6) {
            line.emplace_back(kernel::Line{start, end});
            names.push_back("edge-" + std::to_string(i + 1));
        }
        if (r > 1e-6) {
            line.emplace_back(kernel::Arc{end,
                                          {to.x - way.x * bulge + next.x * bulge, to.y - way.y * bulge + next.y * bulge},
                                          {to.x + next.x * r, to.y + next.y * r}});
            names.push_back("corner-" + std::to_string(i + 1));
        }
    }
    return BoardShape{rim_of(std::move(line), std::move(names)), {}, width, height};
}

std::variant<BoardShape, Refusal> shape_of_sketch(const Feature &sketch) {
    const auto read = sketch::from_json(sketch.params);
    if (const auto *problem = std::get_if<std::string>(&read))
        return not_valid("The sketch " + sketch.name + " cannot be read: " + *problem);
    const auto found = sketch::regions(std::get<sketch::Sketch>(read));
    if (!found.crossings.empty())
        return not_valid("The outline in " + sketch.name + " crosses itself.");
    // The board is the region round all others, which are the insides of its cut-outs.
    const sketch::Region *board = nullptr;
    for (const auto &region : found.list) {
        if (!region.letters.empty())
            return not_valid(sketch.name + " has text; draw the outline in a sketch of its own.");
        if (!board || region.entities.size() > board->entities.size() || (region.entities.size() == board->entities.size() && region.area > board->area))
            board = &region;
    }
    if (!board)
        return not_valid(sketch.name + " has no closed outline. Close the gap where two lines should meet.");
    for (const auto &region : found.list)
        if (&region != board && !std::all_of(region.entities.begin(), region.entities.end(), [&](const std::string &entity) {
                return std::find(board->entities.begin(), board->entities.end(), entity) != board->entities.end();
            }))
            return not_valid(sketch.name + " has more than one closed outline. Keep one for the board.");
    if (found.list.size() != board->pieces.size())
        return not_valid(sketch.name + " has lines across the outline. Keep one closed outline for the board.");
    eval::Step step;
    const auto pieces = eval::model_steps::regions_json(step, sketch, {{board->name}});
    if (step.problem)
        return not_valid(step.problem->reason);
    const auto regions = eval::model_steps::regions_from(json::write(pieces), {});
    if (regions.size() != 1)
        return not_valid(sketch.name + " has no closed outline.");
    const auto &profile = regions.front().profile;
    const auto box = artwork::box_of(profile.outer);
    const artwork::Move move{.e = -box.middle().x, .f = -box.middle().y};
    BoardShape shape;
    shape.width = box.width();
    shape.height = box.height();
    shape.outer = rim_of(artwork::moved(profile.outer, move), regions.front().pieces.front());
    for (std::size_t i = 0; i < profile.holes.size(); ++i)
        shape.cut_outs.push_back(rim_of(artwork::moved(profile.holes[i], move), regions.front().pieces[i + 1]));
    return shape;
}

std::variant<BoardShape, Refusal> shape_of(const Model &model, const Layout &layout) {
    if (layout.board.link)
        return shape_of(*layout.board.link);
    if (layout.board.outline.empty())
        return rectangle(layout.width, layout.height, layout.board.corner);
    const auto [sketch, part] = sketch_args::find_sketch(model, layout.board.outline);
    if (!sketch)
        return not_valid("The sketch with the outline of the board is not there any longer. Choose another, or type a width and a height.");
    return shape_of_sketch(*sketch);
}

} // namespace core::electronics
