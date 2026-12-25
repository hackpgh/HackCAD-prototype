#include "core/drawing/ring.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using Form = kernel::Shadow::Form;
using kernel::Point2;

/** Pieces shorter than this are left out (mm of the model, radians). */
constexpr double SHORT = 1e-4;
constexpr double WHOLE_TURN = 2 * std::numbers::pi;
/** Into how many straight pieces an ellipse is cut. */
constexpr int PIECES = 72;

Mark mark_of(bool hidden, Form form, std::vector<double> numbers) {
    return {.hidden = hidden, .shape = {.form = form, .numbers = std::move(numbers), .closed = false, .hole = false}};
}

/** Adds the pieces of a round edge that lie in the circle: where both circles meet it goes in and out. */
void add_round(const Mark &mark, const Ring &ring, std::vector<Mark> &to) {
    const auto &n = mark.shape.numbers;
    const double radius = n[2], away = std::hypot(n[0] - ring.centre.x, n[1] - ring.centre.y);
    if (away + radius <= ring.radius) {
        to.push_back(mark);
        return;
    }
    if (away >= ring.radius + radius || away + ring.radius <= radius)
        return;
    const double middle = std::atan2(ring.centre.y - n[1], ring.centre.x - n[0]);
    const double half = std::acos(std::clamp((radius * radius + away * away - ring.radius * ring.radius) / (2 * radius * away), -1.0, 1.0));
    const bool arc = mark.shape.form == Form::arc;
    const double start = arc ? n[3] : middle - half, sweep = arc ? sweep_of(mark.shape) : WHOLE_TURN;
    double in = std::fmod(middle - half - start, WHOLE_TURN);
    if (in > 0)
        in -= WHOLE_TURN; // what began before the arc may reach into it
    for (; in < sweep; in += WHOLE_TURN) {
        const double from = std::max(in, 0.0), until = std::min(in + 2 * half, sweep);
        if (until - from > SHORT)
            to.push_back(mark_of(mark.hidden, Form::arc, {n[0], n[1], radius, start + from, start + until}));
        if (!arc)
            return;
    }
}

/** Adds the pieces of a line through points that lie in the circle. */
void add_curve(bool hidden, const std::vector<Point2> &points, const Ring &ring, std::vector<Mark> &to) {
    std::vector<double> run;
    const auto finish = [&] {
        if (run.size() >= 4)
            to.push_back(mark_of(hidden, Form::curve, std::move(run)));
        run.clear();
    };
    for (std::size_t i = 1; i < points.size(); ++i) {
        const auto piece = within(points[i - 1], points[i], ring);
        if (!piece) {
            finish();
            continue;
        }
        if (run.empty() || std::hypot(run[run.size() - 2] - piece->first.x, run.back() - piece->first.y) > SHORT) {
            finish();
            run = {piece->first.x, piece->first.y};
        }
        run.push_back(piece->second.x);
        run.push_back(piece->second.y);
    }
    finish();
}

std::vector<Point2> points_of(const kernel::Shadow &shape) {
    const auto &n = shape.numbers;
    std::vector<Point2> points;
    if (shape.form == Form::curve) {
        for (std::size_t i = 0; i + 1 < n.size(); i += 2)
            points.push_back({n[i], n[i + 1]});
        return points;
    }
    const double focus = std::hypot(n[2] - n[0], n[3] - n[1]), minor = n[4], major = std::hypot(focus, minor);
    const Point2 way = focus > 0 ? Point2{(n[2] - n[0]) / focus, (n[3] - n[1]) / focus} : Point2{1, 0};
    for (int i = 0; i <= PIECES; ++i) {
        const double x = major * std::cos(WHOLE_TURN * i / PIECES), y = minor * std::sin(WHOLE_TURN * i / PIECES);
        points.push_back({n[0] + way.x * x - way.y * y, n[1] + way.y * x + way.x * y});
    }
    return points;
}

} // namespace

std::optional<std::pair<Point2, Point2>> within(const Point2 &from, const Point2 &to, const Ring &ring) {
    const Point2 way{to.x - from.x, to.y - from.y}, out{from.x - ring.centre.x, from.y - ring.centre.y};
    const double a = way.x * way.x + way.y * way.y, b = way.x * out.x + way.y * out.y;
    const double c = out.x * out.x + out.y * out.y - ring.radius * ring.radius, under = b * b - a * c;
    if (a <= 0 || under <= 0)
        return std::nullopt;
    const double first = std::max((-b - std::sqrt(under)) / a, 0.0), last = std::min((-b + std::sqrt(under)) / a, 1.0);
    if ((last - first) * std::sqrt(a) <= SHORT)
        return std::nullopt;
    const auto at = [&](double share) { return Point2{from.x + way.x * share, from.y + way.y * share}; };
    return std::pair{at(first), at(last)};
}

ViewLines within(const ViewLines &lines, const Ring &ring) {
    ViewLines inside;
    inside.cuts = lines.cuts;
    for (const auto &mark : lines.marks) {
        const auto &n = mark.shape.numbers;
        switch (mark.shape.form) {
        case Form::line:
            if (const auto piece = within(Point2{n[0], n[1]}, Point2{n[2], n[3]}, ring))
                inside.marks.push_back(mark_of(mark.hidden, Form::line, {piece->first.x, piece->first.y, piece->second.x, piece->second.y}));
            break;
        case Form::circle:
        case Form::arc:
            add_round(mark, ring, inside.marks);
            break;
        case Form::ellipse:
        case Form::curve:
            add_curve(mark.hidden, points_of(mark.shape), ring, inside.marks);
            break;
        case Form::point:
            break;
        }
    }
    for (auto axis : lines.axes) {
        if (axis.end_on) {
            const double room = ring.radius - std::hypot(axis.centre.x - ring.centre.x, axis.centre.y - ring.centre.y);
            if (room <= 0)
                continue;
            axis.radius = std::min(axis.radius, room);
        } else {
            const auto piece = within(axis.from, axis.to, ring);
            if (!piece)
                continue;
            axis.from = piece->first;
            axis.to = piece->second;
        }
        inside.axes.push_back(axis);
    }
    return inside;
}

} // namespace core::drawing
