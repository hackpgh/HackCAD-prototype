#include "core/cam/milled_board.h"

#include "core/artwork/outlines.h"
#include "core/cam/project_board.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <list>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

json::Value shapes_json(const Copper &copper) {
    json::Array all;
    for (const auto &shape : copper) {
        json::Array lines;
        for (const auto &line : shape.lines) {
            json::Array numbers;
            for (const auto &point : line) {
                numbers.push_back({point.x});
                numbers.push_back({point.y});
            }
            lines.push_back({std::move(numbers)});
        }
        json::Object one{{"lines", {std::move(lines)}}};
        if (shape.radius > 0)
            one.emplace("radius", json::Value{shape.radius});
        if (shape.area)
            one.emplace("area", json::Value{true});
        if (!shape.net.empty())
            one.emplace("net", json::Value{shape.net});
        all.push_back({std::move(one)});
    }
    return {std::move(all)};
}

std::optional<Copper> shapes_from(const json::Value *value) {
    const auto *all = value ? value->as<json::Array>() : nullptr;
    if (!all)
        return {};
    Copper copper;
    for (const auto &one : *all) {
        const auto *lines = one.member("lines") ? one.member("lines")->as<json::Array>() : nullptr;
        if (!lines)
            return {};
        CopperShape shape;
        for (const auto &line : *lines) {
            const auto *numbers = line.as<json::Array>();
            if (!numbers || numbers->empty() || numbers->size() % 2)
                return {};
            auto &points = shape.lines.emplace_back();
            for (std::size_t i = 0; i < numbers->size(); i += 2) {
                const auto *x = (*numbers)[i].as<double>(), *y = (*numbers)[i + 1].as<double>();
                if (!x || !y)
                    return {};
                points.push_back({*x, *y});
            }
        }
        if (const auto *radius = one.member("radius") ? one.member("radius")->as<double>() : nullptr)
            shape.radius = *radius;
        if (const auto *area = one.member("area") ? one.member("area")->as<bool>() : nullptr)
            shape.area = *area;
        if (const auto *net = one.member("net") ? one.member("net")->as<std::string>() : nullptr)
            shape.net = *net;
        copper.push_back(std::move(shape));
    }
    return copper;
}

/** The boards that were read last: a large one is not read again for each question. */
std::shared_ptr<const MilledBoard> read_once(const std::shared_ptr<const std::string> &text) {
    constexpr std::size_t MOST = 4;
    static std::mutex mutex;
    static std::list<std::pair<std::shared_ptr<const std::string>, std::shared_ptr<const MilledBoard>>> kept;
    const std::scoped_lock lock(mutex);
    const auto found = std::ranges::find(kept, text, [](const auto &one) { return one.first; });
    if (found != kept.end()) {
        kept.splice(kept.begin(), kept, found);
        return kept.front().second;
    }
    kept.emplace_front(text, milled_board_from(*text));
    if (kept.size() > MOST)
        kept.pop_back();
    return kept.front().second;
}

/** The edges of a shape, one after the other. */
template <typename Each> void edges_of(const CopperShape &shape, const Each &each) {
    for (const auto &line : shape.lines) {
        if (line.size() == 1)
            each(line.front(), line.front());
        for (std::size_t i = 0; i + 1 < line.size(); ++i)
            each(line[i], line[i + 1]);
        if (shape.area && line.size() > 2)
            each(line.back(), line.front());
    }
}

Point on(Point from, Point to, Point p) {
    const auto way = to - from;
    const double length = cutting::dot(way, way);
    return length > 0 ? from + way * std::clamp(cutting::dot(p - from, way) / length, 0.0, 1.0) : from;
}

/** The point of one line that is nearest to another, and how far it is. */
std::pair<double, Point> between(Point a, Point b, Point c, Point d) {
    const auto side = [](Point p, Point q, Point r) { return cutting::cross(q - p, r - p); };
    if (side(a, b, c) * side(a, b, d) < 0 && side(c, d, a) * side(c, d, b) < 0) {
        const double from = side(c, d, a), to = side(c, d, b);
        return {0, a + (b - a) * (from / (from - to))};
    }
    std::pair<double, Point> best{cutting::apart(a, on(c, d, a)), a};
    for (const auto &[p, q] : {std::pair{b, on(c, d, b)}, std::pair{on(a, b, c), c}, std::pair{on(a, b, d), d}})
        if (const double away = cutting::apart(p, q); away < best.first)
            best = {away, p};
    return best;
}

} // namespace

std::string text_of(const MilledBoard &board) {
    return json::write({json::Object{{"form", {electronics::solid_text(board.form)}}, {"top", shapes_json(board.top)}, {"bottom", shapes_json(board.bottom)}, {"copper", {board.copper}}}});
}

std::shared_ptr<const MilledBoard> milled_board_from(const std::string &text) {
    const auto value = json::parse(text);
    if (!value)
        return nullptr;
    const auto *form = value->member("form") ? value->member("form")->as<std::string>() : nullptr;
    auto read = form ? electronics::form_from(*form) : std::nullopt;
    auto top = shapes_from(value->member("top")), bottom = shapes_from(value->member("bottom"));
    const auto *copper = value->member("copper") ? value->member("copper")->as<double>() : nullptr;
    if (!read || !top || !bottom || !copper)
        return nullptr;
    read->shape.outer.corners = artwork::points_of(read->shape.outer.line, 128); // finer than for drawing: distances are measured to them
    for (auto &rim : read->shape.cut_outs)
        rim.corners = artwork::points_of(rim.line, 128);
    return std::make_shared<const MilledBoard>(MilledBoard{.form = *std::move(read), .top = *std::move(top), .bottom = *std::move(bottom), .copper = *copper});
}

std::optional<BoardCopper> board_copper(const Model &model, const std::string &body) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features) {
            if (feature->id != body || feature->suppressed)
                continue;
            if (feature->type == PROJECT_BOARD)
                return project_copper(model, body);
            if (feature->type != MILLED_BOARD)
                return {};
            const auto data = feature->params.find("data"), at = feature->params.find("at");
            const auto *hash = data == feature->params.end() ? nullptr : data->second.as<std::string>();
            const auto kept = hash ? model.geometry.find(*hash) : model.geometry.end();
            const auto *place = at == feature->params.end() ? nullptr : at->second.as<json::Array>();
            if (kept == model.geometry.end() || !place || place->size() != 12)
                return {};
            BoardCopper result{.board = read_once(kept->second), .at = {}};
            std::array<double, 12> numbers{};
            for (std::size_t i = 0; i < numbers.size(); ++i) {
                const auto *number = (*place)[i].as<double>();
                if (!number)
                    return {};
                numbers[i] = *number;
            }
            std::copy_n(numbers.begin(), 9, result.at.turn.begin());
            result.at.shift = {numbers[9], numbers[10], numbers[11]};
            return result.board ? std::optional(std::move(result)) : std::nullopt;
        }
    return {};
}

CopperSide copper_side(const BoardCopper &source, const Workpiece &piece) {
    if (!source.problem.empty())
        return {.problem = source.problem};
    constexpr double SAME = 0.02;
    const auto &board = *source.board;
    const auto seen = [&](Point p, double z) { return piece.frame.in_machine(kernel::applied(source.at, {p.x, p.y, z})); };
    cutting::Box box;
    double low = 1e300, high = -1e300;
    for (const auto &corner : board.form.shape.outer.corners)
        for (const double z : {0.0, board.form.thickness}) {
            const auto at = seen({corner.x, corner.y}, z);
            box.add(Point{at.x, at.y});
            low = std::min(low, at.z);
            high = std::max(high, at.z);
        }
    const auto off = [](double one, double other) { return std::abs(one - other) > SAME; };
    const double up = seen({0, 0}, board.form.thickness).z - seen({0, 0}, 0).z;
    if (off(std::abs(up), board.form.thickness))
        return {.problem = "The board does not lie flat in this setup."};
    if (off(low, piece.bottom) || off(high, piece.top) || off(box.low.x, piece.around.low.x) || off(box.low.y, piece.around.low.y) || off(box.high.x, piece.around.high.x) || off(box.high.y, piece.around.high.y))
        return {.problem = "The board was changed or moved after its layers were imported, so nobody knows where its copper is now. Import the layers again."};
    const auto moved = [&](const Copper &copper) {
        auto result = copper;
        for (auto &shape : result)
            for (auto &line : shape.lines)
                for (auto &point : line) {
                    const auto at = seen(point, 0);
                    point = {at.x, at.y};
                }
        return result;
    };
    const bool top = up > 0;
    return {.copper = moved(top ? board.top : board.bottom), .below = moved(top ? board.bottom : board.top), .top = top};
}

// trace: R-CAM-036.C6
std::vector<EdgeGap> near_edge(const MilledBoard &board, double least) {
    std::vector<std::pair<Point, Point>> edges;
    const auto take = [&](const electronics::Rim &rim) {
        for (std::size_t i = 0; i < rim.corners.size(); ++i) {
            const auto &from = rim.corners[i], &to = rim.corners[(i + 1) % rim.corners.size()];
            edges.push_back({{from.x, from.y}, {to.x, to.y}});
        }
    };
    take(board.form.shape.outer);
    for (const auto &rim : board.form.shape.cut_outs)
        take(rim);
    std::vector<EdgeGap> result;
    for (const bool top : {true, false})
        for (const auto &shape : top ? board.top : board.bottom) {
            EdgeGap nearest{.at = {}, .width = least, .top = top};
            const double reach = least + shape.radius;
            edges_of(shape, [&](Point a, Point b) {
                for (const auto &[c, d] : edges) {
                    if (std::max(a.x, b.x) + reach < std::min(c.x, d.x) || std::max(c.x, d.x) + reach < std::min(a.x, b.x) || std::max(a.y, b.y) + reach < std::min(c.y, d.y) || std::max(c.y, d.y) + reach < std::min(a.y, b.y))
                        continue;
                    const auto [away, at] = between(a, b, c, d);
                    if (const double width = std::max(0.0, away - shape.radius); width < nearest.width - 1e-6)
                        nearest = {.at = at, .width = width, .top = top};
                }
            });
            if (nearest.width < least)
                result.push_back(nearest);
        }
    std::ranges::stable_sort(result, {}, &EdgeGap::width);
    return result;
}

} // namespace core::cam
