#include "core/electronics/make_room.h"

#include "core/electronics/copper.h"
#include "core/electronics/flat.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <optional>
#include <utility>
#include <vector>

namespace core::electronics {

using kernel::Point2;

std::vector<Point2> corners_on(const RouteMap &map, const std::vector<RouteSpot> &corners) {
    std::vector<Point2> result;
    result.reserve(corners.size());
    for (const auto &one : corners)
        result.push_back(map.grid.at(one.cell));
    return result;
}

namespace {

constexpr double FORGIVEN = 1e-7; ///< What only the arithmetic makes of it.
constexpr double LOOK_EVERY = 0.05; ///< Along a trace, in mm.
constexpr double WHOLE = 1e9;

/** A trace by the length along it. */
class Line {
public:
    explicit Line(const std::vector<Point2> &points) : m_points(points), m_at{0} {
        for (std::size_t i = 1; i < points.size(); ++i)
            m_at.push_back(m_at.back() + std::hypot(points[i].x - points[i - 1].x, points[i].y - points[i - 1].y));
    }

    [[nodiscard]] double length() const { return m_at.back(); }

    [[nodiscard]] Point2 at(double along) const {
        for (std::size_t i = 1; i < m_points.size(); ++i)
            if (along <= m_at[i] || i + 1 == m_points.size()) {
                const double piece = m_at[i] - m_at[i - 1], part = piece > 0 ? std::clamp((along - m_at[i - 1]) / piece, 0.0, 1.0) : 0;
                const auto &a = m_points[i - 1], &b = m_points[i];
                return part >= 1 ? b : Point2{a.x + part * (b.x - a.x), a.y + part * (b.y - a.y)};
            }
        return m_points.front();
    }

    /** The corners strictly between two places. */
    [[nodiscard]] std::vector<Point2> between(double from, double to) const {
        std::vector<Point2> result;
        for (std::size_t i = 0; i < m_points.size(); ++i)
            if (m_at[i] > from && m_at[i] < to)
                result.push_back(m_points[i]);
        return result;
    }

    /** Where it is nearest to a point. */
    [[nodiscard]] double nearest(Point2 to) const {
        double best = 0, least = WHOLE;
        for (std::size_t i = 1; i < m_points.size(); ++i) {
            const auto &a = m_points[i - 1], &b = m_points[i];
            const double piece = m_at[i] - m_at[i - 1];
            const double part = piece > 0 ? std::clamp(((to.x - a.x) * (b.x - a.x) + (to.y - a.y) * (b.y - a.y)) / (piece * piece), 0.0, 1.0) : 0;
            if (const double off = std::hypot(a.x + part * (b.x - a.x) - to.x, a.y + part * (b.y - a.y) - to.y); off < least - 1e-9) {
                least = off;
                best = m_at[i - 1] + part * piece;
            }
        }
        return best;
    }

private:
    std::vector<Point2> m_points;
    std::vector<double> m_at;
};

struct Stretch {
    double from = 0, to = 0;
};

class Shift {
public:
    Shift(const RouteGround &ground, Layout &layout, const RouteWish &wish, const std::function<bool()> &stop)
        : m_ground(ground), m_layout(layout), m_wish(wish), m_stop(stop), m_copper(copper_of(layout, ground.parts)) {}

    /** The first unlocked trace that is too close to what is settled. */
    [[nodiscard]] std::optional<std::size_t> next() const {
        for (std::size_t i = 0; i < m_layout.board.traces.size(); ++i) {
            const auto &trace = m_layout.board.traces[i];
            if (!trace.locked && !m_wish.settled.contains(trace.id) && !close_stretches(trace).empty())
                return i;
        }
        return std::nullopt;
    }

    /** Leads a trace round what is settled; false when it finds no way. */
    bool move(Trace &trace) {
        const Line line(trace.points);
        const auto close = close_stretches(trace);
        if (close.front().from <= 0 || close.back().to >= line.length())
            return false; // an end stays where it is
        const auto kept = kept_places(trace, line);
        for (const auto others : {RouteWish::Others::block, RouteWish::Others::push}) {
            RouteWish wish = m_wish;
            wish.net = trace.net;
            wish.width = trace.width;
            wish.top = trace.top;
            wish.bottom = !trace.top;
            wish.vias = false;
            wish.others = others;
            wish.through = line.at(close.front().from);
            const auto map = map_of(m_ground, m_layout, m_copper, wish);
            for (const double more : {3.0, 10.0, WHOLE}) {
                if (m_stop && m_stop())
                    return false;
                if (auto points = led_round(map, line, wide(close, more, line.length()), kept, trace)) {
                    trace.points = std::move(*points);
                    return true;
                }
            }
        }
        return false;
    }

private:
    [[nodiscard]] std::vector<Stretch> close_stretches(const Trace &trace) const {
        std::vector<const Copper *> close_by;
        const auto pieces = pieces_of(trace);
        for (const auto &one : m_copper)
            if (m_wish.settled.contains(one.item) && one.net != trace.net && (trace.top ? one.top : one.bottom))
                for (const auto &shape : one.shapes)
                    if (std::any_of(pieces.begin(), pieces.end(), [&](const Flat &piece) { return distance(piece, shape) < m_ground.rules.clearance - FORGIVEN; })) {
                        close_by.push_back(&one);
                        break;
                    }
        std::vector<Stretch> result;
        if (close_by.empty())
            return result;
        const Line line(trace.points);
        const auto count = std::size_t(std::ceil(line.length() / LOOK_EVERY));
        for (std::size_t i = 0; i <= count; ++i) {
            const double along = std::min(line.length(), double(i) * LOOK_EVERY);
            const Flat here{{line.at(along)}, trace.width / 2};
            const bool close = std::any_of(close_by.begin(), close_by.end(), [&](const Copper *one) {
                return std::any_of(one->shapes.begin(), one->shapes.end(), [&](const Flat &shape) { return distance(here, shape) < m_ground.rules.clearance - FORGIVEN; });
            });
            if (!close)
                continue;
            if (!result.empty() && along - result.back().to < 2 * LOOK_EVERY)
                result.back().to = along;
            else
                result.push_back({along, along});
        }
        if (result.empty()) // closer than a look can see
            result.push_back({line.length() / 2, line.length() / 2});
        return result;
    }

    /** The places where other copper of the net joins a trace on its way. */
    [[nodiscard]] std::vector<double> kept_places(const Trace &trace, const Line &line) const {
        std::vector<double> result;
        const auto own = std::find_if(m_copper.begin(), m_copper.end(), [&](const Copper &one) { return one.item == trace.id; });
        const auto keep = [&](Point2 at) {
            const double along = line.nearest(at);
            if (along > RouteGrid::STEP && along < line.length() - RouteGrid::STEP)
                result.push_back(along);
        };
        for (const auto &one : m_copper) {
            if (one.net != trace.net || one.item == trace.id || !same_layer(one, *own) || gap_between(one, *own).distance > 0)
                continue;
            if (one.kind != Copper::Kind::trace) {
                const auto box = box_of(one.shapes.front());
                keep({(box.low.x + box.high.x) / 2, (box.low.y + box.high.y) / 2});
                continue;
            }
            bool by_end = false;
            for (const auto &end : {one.shapes.front().core.front(), one.shapes.back().core.back()})
                if (std::any_of(own->shapes.begin(), own->shapes.end(), [&](const Flat &shape) { return distance({{end}, one.shapes.front().radius}, shape) <= 0; })) {
                    keep(end);
                    by_end = true;
                }
            if (!by_end)
                keep(gap_between(one, *own).at);
        }
        std::sort(result.begin(), result.end());
        return result;
    }

    static std::vector<Stretch> wide(const std::vector<Stretch> &close, double more, double length) {
        std::vector<Stretch> result;
        for (const auto &one : close) {
            const Stretch now{std::max(0.0, one.from - more), std::min(length, one.to + more)};
            if (!result.empty() && now.from <= result.back().to)
                result.back().to = now.to;
            else
                result.push_back(now);
        }
        return result;
    }

    std::optional<std::vector<Point2>> led_round(const RouteMap &map, const Line &line, const std::vector<Stretch> &stretches, const std::vector<double> &kept, const Trace &trace) const {
        std::vector<Point2> points{line.at(0)};
        const auto add = [&](Point2 point) {
            if (std::hypot(point.x - points.back().x, point.y - points.back().y) > 1e-6)
                points.push_back(point);
        };
        double done = 0;
        for (const auto &stretch : stretches) {
            for (const auto &corner : line.between(done, stretch.from))
                add(corner);
            std::vector<double> stops{stretch.from};
            std::copy_if(kept.begin(), kept.end(), std::back_inserter(stops), [&](double one) { return one > stretch.from && one < stretch.to; });
            stops.push_back(stretch.to);
            add(line.at(stretch.from));
            for (std::size_t i = 1; i < stops.size(); ++i) {
                const auto way = find_way(map, {{map.grid.nearest(line.at(stops[i - 1])), trace.top}}, {{map.grid.nearest(line.at(stops[i])), trace.top}}, {}, m_stop);
                if (!way)
                    return std::nullopt;
                for (const auto &corner : without_jogs(corners_on(map, way->corners), line.at(stops[i - 1]), line.at(stops[i]), trace))
                    add(corner);
                add(line.at(stops[i]));
            }
            done = stretch.to;
        }
        for (const auto &corner : line.between(done, line.length()))
            add(corner);
        add(line.at(line.length()));
        return without_straight(points);
    }

    /** Without the tiny pieces between the grid and the places where a way starts and ends, if there is room without them. */
    [[nodiscard]] std::vector<Point2> without_jogs(std::vector<Point2> corners, Point2 start, Point2 end, const Trace &trace) const {
        const auto tiny = [](Point2 a, Point2 b) { return std::hypot(a.x - b.x, a.y - b.y) < RouteGrid::STEP; };
        if (corners.size() > 1 && tiny(corners.front(), start) && clear({{start, corners[1]}, trace.width / 2}, trace))
            corners.erase(corners.begin());
        if (!corners.empty() && tiny(corners.back(), end) && clear({{corners.size() > 1 ? corners[corners.size() - 2] : start, end}, trace.width / 2}, trace))
            corners.pop_back();
        return corners;
    }

    /** Whether a piece of a trace is as far from copper that does not give way as the rules say. */
    [[nodiscard]] bool clear(const Flat &piece, const Trace &trace) const {
        return std::all_of(m_copper.begin(), m_copper.end(), [&](const Copper &one) {
            return one.net == trace.net || !(trace.top ? one.top : one.bottom) || pushable(m_layout.board, m_wish, one.item) ||
                   std::all_of(one.shapes.begin(), one.shapes.end(), [&](const Flat &shape) { return distance(piece, shape) >= m_ground.rules.clearance; });
        });
    }

    /** Without the corners where a line only goes on. */
    static std::vector<Point2> without_straight(const std::vector<Point2> &points) {
        std::vector<Point2> result;
        for (std::size_t i = 0; i < points.size(); ++i) {
            if (i > 0 && i + 1 < points.size()) {
                const Point2 in{points[i].x - result.back().x, points[i].y - result.back().y}, out{points[i + 1].x - points[i].x, points[i + 1].y - points[i].y};
                if (std::abs(in.x * out.y - in.y * out.x) < 1e-9 && in.x * out.x + in.y * out.y > 0)
                    continue;
            }
            result.push_back(points[i]);
        }
        return result;
    }

    const RouteGround &m_ground;
    Layout &m_layout;
    const RouteWish &m_wish;
    const std::function<bool()> &m_stop;
    std::vector<Copper> m_copper;
};

} // namespace

std::optional<std::string> make_room(const RouteGround &ground, Layout &layout, RouteWish wish, const std::function<bool()> &stop) {
    while (true) {
        Shift shift(ground, layout, wish, stop);
        const auto next = shift.next();
        if (!next)
            return std::nullopt;
        auto &trace = layout.board.traces[*next];
        if (!shift.move(trace))
            return trace.id;
        wish.settled.insert(trace.id);
    }
}

} // namespace core::electronics
