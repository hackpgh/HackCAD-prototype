#include "core/drawing/dimension_room.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <vector>

namespace core::drawing {
namespace {

using kernel::Point2;
using Form = Measured::Form;

constexpr double PI = std::numbers::pi;
/** Tracks on one side of a view, and how near two dimension lines may be. */
constexpr int TRACKS = 12;
constexpr double APART = 3;
/** Where a round one's label is tried: directions this far apart, from 45 degrees, at these distances from the rim. */
constexpr double DIRECTION = PI / 12, NEAREST = 8, STEP = 6, FARTHEST = 56;
/** The bow of an angle is tried from this radius to that one. */
constexpr double BOW_FROM = 10, BOW_TO = 60, BOW_STEP = 5;
/** A label beside its own dimension line starts this far past the arrow. */
constexpr double BESIDE = 9;

double dot(const Point2 &a, const Point2 &b) { return a.x * b.x + a.y * b.y; }

double distance(const Point2 &point, const Stroke &line) {
    const Point2 way{line.to.x - line.from.x, line.to.y - line.from.y};
    const double size = dot(way, way);
    const double share = size > 0 ? std::clamp(dot({point.x - line.from.x, point.y - line.from.y}, way) / size, 0.0, 1.0) : 0;
    return std::hypot(point.x - line.from.x - way.x * share, point.y - line.from.y - way.y * share);
}

/** Whether two lines cross or come nearer than APART. */
bool too_near(const Stroke &a, const Stroke &b) {
    const auto side = [](const Stroke &line, const Point2 &point) {
        return (line.to.x - line.from.x) * (point.y - line.from.y) - (line.to.y - line.from.y) * (point.x - line.from.x);
    };
    if (side(a, b.from) * side(a, b.to) < 0 && side(b, a.from) * side(b, a.to) < 0)
        return true;
    return std::min({distance(a.from, b), distance(a.to, b), distance(b.from, a), distance(b.to, a)}) < APART;
}

/** A bow as short straight pieces. */
void add_bow(std::vector<Stroke> &to, const Bow &bow) {
    const int steps = std::max(1, static_cast<int>(std::ceil(std::abs(bow.sweep) / (PI / 36))));
    const auto at = [&](int i) {
        const double angle = bow.start + bow.sweep * i / steps;
        return Point2{bow.centre.x + bow.radius * std::cos(angle), bow.centre.y + bow.radius * std::sin(angle)};
    };
    for (int i = 0; i < steps; ++i)
        to.push_back({at(i), at(i + 1)});
}

std::vector<Stroke> main_lines(const Drawn &drawn) {
    auto lines = drawn.lines;
    for (const auto &bow : drawn.bows)
        add_bow(lines, bow);
    return lines;
}

bool holds(const Rect &rect, const Point2 &point) { return inside({.x = point.x, .y = point.y, .width = 0, .height = 0}, rect); }

/** Whether a dimension drawn like this covers nothing and nothing covers it. */
bool fits(const Room &room, std::size_t own, const Drawn &drawn) {
    const auto lines = main_lines(drawn);
    if (!inside(drawn.label, room.border) ||
        std::any_of(lines.begin(), lines.end(), [&](const Stroke &line) { return !holds(room.border, line.from) || !holds(room.border, line.to); }))
        return false;
    const auto covered = [&](const std::vector<Stroke> &by) {
        return std::any_of(by.begin(), by.end(), [&](const Stroke &line) { return crosses(line, drawn.label); });
    };
    if (covered(room.edges) || covered(room.lines) || covered(room.extensions))
        return false;
    const auto crossed = [&](const Rect &rect) {
        const auto by = [&](const Stroke &line) { return crosses(line, rect); };
        return overlap(rect, drawn.label) || std::any_of(lines.begin(), lines.end(), by) ||
               std::any_of(drawn.extensions.begin(), drawn.extensions.end(), by);
    };
    if (std::any_of(room.labels.begin(), room.labels.end(), crossed))
        return false;
    for (std::size_t i = 0; i < room.views.size(); ++i)
        if (i != own && crossed(room.views[i]))
            return false;
    return std::none_of(lines.begin(), lines.end(), [&](const Stroke &line) {
        return std::any_of(room.lines.begin(), room.lines.end(), [&](const Stroke &other) { return too_near(line, other); });
    });
}

/** The places for a length: on each track the nearer side first, in the middle of its line or past one of its ends. */
std::vector<Label> straight_places(const Wish &wish, const Rect &outline) {
    const auto &way = wish.measured.way;
    const Point2 up{-way.y, way.x};
    double low = 1e300, high = -1e300, bottom = 1e300, top = -1e300, from = 1e300, to = -1e300;
    for (const auto *side : {&wish.measured.first, &wish.measured.second})
        for (const auto &one : *side) {
            const auto at = wish.paper.at(one);
            low = std::min(low, dot(at, up));
            high = std::max(high, dot(at, up));
            from = std::min(from, dot(at, way));
            to = std::max(to, dot(at, way));
        }
    for (const double x : {outline.x, outline.x + outline.width})
        for (const double y : {outline.y, outline.y + outline.height}) {
            bottom = std::min(bottom, dot({x, y}, up));
            top = std::max(top, dot({x, y}, up));
        }
    const bool below_first = low - bottom < top - high;
    const auto room = label_around({}, wish.text);
    const double taken = std::abs(way.x) * room.width + std::abs(way.y) * room.height;
    const double past = (to - from) / 2 + BESIDE + taken / 2;
    // Between ends as near as these a label would stand in the way of the extension lines of the next tracks.
    const bool beside = to - from < taken;
    const std::array<double, 3> alongs = beside ? std::array{past, -past, 0.0} : std::array{0.0, past, -past};
    std::vector<Label> places;
    for (int track = 0; track < TRACKS; ++track)
        for (const bool below : {below_first, !below_first}) {
            const double out = FIRST_TRACK + track * NEXT_TRACK;
            const double across = below ? low - (bottom - out) : top + out - high;
            for (const double along : alongs)
                places.push_back({.along = along, .across = across, .below = below});
        }
    return places;
}

std::vector<Label> places_for(const Wish &wish, const Rect &outline) {
    if (wish.measured.form == Form::straight)
        return straight_places(wish, outline);
    std::vector<Label> places;
    if (wish.measured.form == Form::angle) {
        for (double radius = BOW_FROM; radius <= BOW_TO; radius += BOW_STEP)
            for (const double share : {0.5, 0.3, 0.7})
                places.push_back({.along = share, .across = radius});
        return places;
    }
    const double first = wish.measured.form == Form::radius ? wish.measured.start + wish.measured.sweep / 2 : PI / 4;
    for (double out = NEAREST; out <= FARTHEST; out += STEP)
        for (int i = 0; i < 24; ++i) { // 0, 1, -1, 2, -2 and so on
            const double direction = first + (i % 2 ? 1 : -1) * ((i + 1) / 2) * DIRECTION;
            if (wish.measured.form == Form::radius && std::abs(direction - first) > wish.measured.sweep / 2 + 1e-9)
                continue;
            places.push_back({.along = direction, .across = out});
        }
    return places;
}

} // namespace

bool crosses(const Stroke &line, const Rect &rect) {
    double enter = 0, leave = 1;
    const auto clip = [&](double from, double step, double low, double high) {
        if (std::abs(step) < 1e-12)
            return from > low && from < high;
        const double a = (low - from) / step, b = (high - from) / step;
        enter = std::max(enter, std::min(a, b));
        leave = std::min(leave, std::max(a, b));
        return true;
    };
    return clip(line.from.x, line.to.x - line.from.x, rect.x, rect.x + rect.width) &&
           clip(line.from.y, line.to.y - line.from.y, rect.y, rect.y + rect.height) && enter < leave;
}

std::vector<Stroke> visible_edges(const ViewLines &lines, const OnPaper &paper) {
    std::vector<Stroke> edges;
    for (const auto &mark : lines.marks) {
        if (mark.hidden)
            continue;
        const auto &n = mark.shape.numbers;
        using Shape = kernel::Shadow::Form;
        switch (mark.shape.form) {
        case Shape::line:
            edges.push_back({paper.at(n[0], n[1]), paper.at(n[2], n[3])});
            break;
        case Shape::circle:
            add_bow(edges, {paper.at(n[0], n[1]), n[2] * paper.scale, 0, 2 * PI});
            break;
        case Shape::arc:
            add_bow(edges, {paper.at(n[0], n[1]), n[2] * paper.scale, n[3], sweep_of(mark.shape)});
            break;
        case Shape::ellipse: {
            const Point2 focus{n[2] - n[0], n[3] - n[1]};
            const double minor = n[4], major = std::hypot(minor, std::hypot(focus.x, focus.y)), turn = std::atan2(focus.y, focus.x);
            const auto at = [&](int i) {
                const double x = major * std::cos(i * PI / 36), y = minor * std::sin(i * PI / 36);
                return paper.at(n[0] + x * std::cos(turn) - y * std::sin(turn), n[1] + x * std::sin(turn) + y * std::cos(turn));
            };
            for (int i = 0; i < 72; ++i)
                edges.push_back({at(i), at(i + 1)});
            break;
        }
        case Shape::curve:
            for (std::size_t i = 0; i + 3 < n.size(); i += 2)
                edges.push_back({paper.at(n[i], n[i + 1]), paper.at(n[i + 2], n[i + 3])});
            break;
        case Shape::point:
            break;
        }
    }
    return edges;
}

bool covers(const Rect &rect, const std::vector<Stroke> &lines) {
    return std::any_of(lines.begin(), lines.end(), [&](const Stroke &line) { return crosses(line, rect); });
}

bool covers(const Rect &rect, const std::vector<Rect> &others) {
    return std::any_of(others.begin(), others.end(), [&](const Rect &other) { return overlap(other, rect); });
}

Point2 nearest(const Rect &rect, const Point2 &to) {
    return {std::clamp(to.x, rect.x, rect.x + rect.width), std::clamp(to.y, rect.y, rect.y + rect.height)};
}

void take(Room &room, const Drawn &drawn) {
    room.labels.push_back(drawn.label);
    const auto lines = main_lines(drawn);
    room.lines.insert(room.lines.end(), lines.begin(), lines.end());
    room.extensions.insert(room.extensions.end(), drawn.extensions.begin(), drawn.extensions.end());
}

std::optional<Label> find_room(Room &room, const Wish &wish) {
    for (const auto &label : places_for(wish, room.views.at(wish.view)))
        if (const auto one = drawn(wish.measured, label, wish.paper, wish.text); fits(room, wish.view, one)) {
            take(room, one);
            return label;
        }
    return std::nullopt;
}

bool goes_before(const Wish &a, const Wish &b) {
    if (a.machined != b.machined)
        return a.machined;
    const bool straight_a = a.measured.form == Form::straight, straight_b = b.measured.form == Form::straight;
    if (straight_a != straight_b)
        return straight_a;
    return a.measured.value < b.measured.value - 1e-9;
}

} // namespace core::drawing
