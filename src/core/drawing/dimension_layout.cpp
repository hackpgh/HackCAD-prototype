#include "core/drawing/dimension_layout.h"

#include "core/drawing/shown.h"
#include "core/sketch/words.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using kernel::Point2;
using Form = Measured::Form;

constexpr double PI = std::numbers::pi;
/** An extension line starts this far from what is measured, and goes this far past the dimension line. */
constexpr double FREE = 1, PAST = 2;
/** The width of a character of the label, and the room on both sides of the text and above and below it. */
constexpr double CHARACTER = 2.3, ASIDE = 1, ABOVE = 0.5;
/** Arrows between lines nearer than this point at them from outside, with tails of this length. */
constexpr double NARROW = 8, TAIL = 5;
/** The level piece between a leader and its label. */
constexpr double SHOULDER = 4;
/** Two points nearer than this to level or upright are measured only along them. */
constexpr double STRAIGHT = 1e-6;
/** The sign before a deviation below 0. */
constexpr const char *MINUS = "\u2212";

Point2 plus(const Point2 &a, const Point2 &b, double times = 1) { return {a.x + b.x * times, a.y + b.y * times}; }
Point2 minus(const Point2 &a, const Point2 &b) { return plus(a, b, -1); }
double dot(const Point2 &a, const Point2 &b) { return a.x * b.x + a.y * b.y; }
double length(const Point2 &a) { return std::hypot(a.x, a.y); }
Point2 left_of(const Point2 &way) { return {-way.y, way.x}; }
Point2 towards(double angle) { return {std::cos(angle), std::sin(angle)}; }
double angle_of(const Point2 &way) { return std::atan2(way.y, way.x); }

/** An angle from 0 to a full turn. */
double full(double angle) {
    const double rest = std::fmod(angle, 2 * PI);
    return rest < 0 ? rest + 2 * PI : rest;
}

/** The way an edge of an angle runs from where the edges meet to its farther end. */
Point2 way_out(const std::vector<Point2> &ends, const Point2 &centre) {
    Point2 best;
    for (const auto &end : ends)
        if (const auto way = minus(end, centre); length(way) > length(best))
            best = way;
    const double size = length(best);
    return size > 0 ? Point2{best.x / size, best.y / size} : Point2{1, 0};
}

/** The pieces of a line that a label does not cover. */
std::vector<Stroke> around(const Stroke &line, const Rect &label) {
    const auto way = minus(line.to, line.from);
    double enter = 0, leave = 1;
    const auto clip = [&](double from, double step, double low, double high) {
        if (std::abs(step) < 1e-12) {
            if (from <= low || from >= high)
                leave = -1;
            return;
        }
        const double a = (low - from) / step, b = (high - from) / step;
        enter = std::max(enter, std::min(a, b));
        leave = std::min(leave, std::max(a, b));
    };
    clip(line.from.x, way.x, label.x, label.x + label.width);
    clip(line.from.y, way.y, label.y, label.y + label.height);
    if (enter >= leave)
        return {line};
    std::vector<Stroke> pieces;
    if (enter > 1e-9)
        pieces.push_back({line.from, plus(line.from, way, enter)});
    if (leave < 1 - 1e-9)
        pieces.push_back({plus(line.from, way, leave), line.to});
    return pieces;
}

void add(std::vector<Stroke> &to, const std::vector<Stroke> &pieces) { to.insert(to.end(), pieces.begin(), pieces.end()); }

/** What a length spans on paper: along its way from `from` to `to`, and square to it from `low` to `high`. */
struct Span {
    Point2 way, up;
    double from = 0, to = 0, low = 0, high = 0;
    std::vector<Point2> first = {}, second = {};
};

Span span_of(const Measured &measured, const OnPaper &paper) {
    Span span{.way = measured.way, .up = left_of(measured.way)};
    for (const auto &one : measured.first)
        span.first.push_back(paper.at(one));
    for (const auto &one : measured.second)
        span.second.push_back(paper.at(one));
    if (span.first.empty() || span.second.empty())
        return span;
    span.from = dot(span.first.front(), span.way);
    span.to = dot(span.second.front(), span.way);
    if (span.from > span.to) {
        std::swap(span.from, span.to);
        std::swap(span.first, span.second);
    }
    span.low = span.high = dot(span.first.front(), span.up);
    for (const auto *side : {&span.first, &span.second})
        for (const auto &one : *side) {
            span.low = std::min(span.low, dot(one, span.up));
            span.high = std::max(span.high, dot(one, span.up));
        }
    return span;
}

/** An extension line from the nearest of some points to a dimension line at a level; none when it is there already. */
void extend(std::vector<Stroke> &to, const std::vector<Point2> &points, const Span &span, double level) {
    const auto nearest = std::min_element(points.begin(), points.end(), [&](const Point2 &a, const Point2 &b) {
        return std::abs(dot(a, span.up) - level) < std::abs(dot(b, span.up) - level);
    });
    const double gap = level - dot(*nearest, span.up);
    if (std::abs(gap) <= FREE)
        return;
    const double side = gap > 0 ? 1 : -1;
    to.push_back({plus(*nearest, span.up, side * FREE), plus(*nearest, span.up, gap + side * PAST)});
}

void draw_straight(Drawn &result, const Measured &measured, const Label &label, const OnPaper &paper) {
    const auto span = span_of(measured, paper);
    if (span.first.empty())
        return;
    const double level = label.below ? span.low - label.across : span.high + label.across;
    const double along = (span.from + span.to) / 2 + label.along;
    const auto on_line = [&](double at) { return plus(plus({}, span.way, at), span.up, level); };
    result.label = label_around(on_line(along), result.text);
    extend(result.extensions, span.first, span, level);
    extend(result.extensions, span.second, span, level);
    // The label takes so much of the line; when it leaves no room for the arrows between the ends, they point from outside.
    const double taken = std::abs(span.way.x) * result.label.width + std::abs(span.way.y) * result.label.height;
    const double size = span.to - span.from;
    const bool narrow = size < NARROW || (std::abs(label.along) < (size + taken) / 2 && size < taken + 2 * ARROW);
    const double out = narrow ? ARROW + TAIL : 0;
    const double from = std::min(span.from - out, along), to = std::max(span.to + out, along);
    add(result.lines, around({on_line(from), on_line(to)}, result.label));
    const double inwards = narrow ? 1 : -1;
    result.arrows = {{on_line(span.from), plus({}, span.way, inwards)}, {on_line(span.to), plus({}, span.way, -inwards)}};
}

/** The direction nearest to another that points at an arc. */
double within(const Measured &measured, double direction) {
    if (measured.sweep >= 2 * PI - 1e-9)
        return direction;
    const double past = full(direction - measured.start);
    if (past <= measured.sweep)
        return direction;
    return past - measured.sweep < 2 * PI - past ? measured.start + measured.sweep : measured.start;
}

void draw_round(Drawn &result, const Measured &measured, const Label &label, const OnPaper &paper) {
    const auto centre = paper.at(measured.centre);
    const auto way = towards(within(measured, label.along));
    const double rim = measured.radius * paper.scale;
    const auto tip = plus(centre, way, rim), elbow = plus(centre, way, rim + label.across);
    if (label.across < 0) { // inside: the label at the end of the leader
        result.label = label_around(elbow, result.text);
        add(result.lines, around({elbow, tip}, result.label));
        result.arrows = {{tip, way}};
        return;
    }
    const double side = way.x >= -1e-9 ? 1 : -1;
    const Point2 end{elbow.x + side * SHOULDER, elbow.y};
    const auto room = label_around({}, result.text);
    result.label = label_around({end.x + side * room.width / 2, end.y}, result.text);
    result.lines = {{tip, elbow}, {elbow, end}};
    result.arrows = {{tip, {-way.x, -way.y}}};
}

/** The pieces of a bow that a label does not cover, found at steps of half a degree. */
std::vector<Bow> around(const Bow &bow, const Rect &label) {
    std::vector<Bow> pieces;
    const int steps = std::max(2, static_cast<int>(std::ceil(bow.sweep / (PI / 360))));
    const double step = bow.sweep / steps;
    bool open = false;
    for (int i = 0; i < steps; ++i) {
        const auto at = plus(bow.centre, towards(bow.start + (i + 0.5) * step), bow.radius);
        const bool covered = at.x > label.x && at.x < label.x + label.width && at.y > label.y && at.y < label.y + label.height;
        if (!covered && !open)
            pieces.push_back({bow.centre, bow.radius, bow.start + i * step, 0});
        if (!covered)
            pieces.back().sweep += step;
        open = !covered;
    }
    return pieces;
}

void draw_angle(Drawn &result, const Measured &measured, const Label &label, const OnPaper &paper) {
    const auto centre = paper.at(measured.centre);
    const double radius = std::max(label.across, 1.0);
    result.label = label_around(plus(centre, towards(measured.start + measured.sweep * label.along), radius), result.text);
    const bool narrow = measured.sweep * radius < NARROW;
    const double out = narrow ? (ARROW + TAIL) / radius : 0;
    result.bows = around({centre, radius, measured.start - out, measured.sweep + 2 * out}, result.label);
    const double ends[] = {measured.start, measured.start + measured.sweep};
    for (int i = 0; i < 2; ++i) {
        const auto way = towards(ends[i]);
        const auto tip = plus(centre, way, radius);
        // An arrow points along the bow at its edge; from outside when there is no room between them.
        const double turn = (i == 0) != narrow ? -1 : 1;
        result.arrows.push_back({tip, plus({}, left_of(way), turn)});
        // The edge itself reaches from `from` to `to` on this ray; the bow may lie past either end.
        const auto &points = i == 0 ? measured.first : measured.second;
        if (points.empty())
            continue;
        double from = 1e300, to = -1e300;
        for (const auto &one : points) {
            const double on = dot(minus(paper.at(one), centre), way);
            from = std::min(from, on);
            to = std::max(to, on);
        }
        to = std::max(to, 0.0);
        if (radius > to + FREE)
            result.extensions.push_back({plus(centre, way, to + FREE), plus(centre, way, radius + PAST)});
        else if (from > 0 && radius < from - FREE)
            result.extensions.push_back({plus(centre, way, from - FREE), plus(centre, way, radius - PAST)});
    }
}

/** How two points are measured when the label is somewhere, as the sketch does it: along them, level (1) or upright (2). */
int turn_at(const Measured &measured, const Point2 &at, const OnPaper &paper) {
    const auto a = paper.at(measured.first.front()), b = paper.at(measured.second.front());
    if (std::abs(a.x - b.x) < STRAIGHT || std::abs(a.y - b.y) < STRAIGHT)
        return 0;
    const bool in_x = at.x > std::min(a.x, b.x) && at.x < std::max(a.x, b.x);
    const bool in_y = at.y > std::min(a.y, b.y) && at.y < std::max(a.y, b.y);
    return in_x == in_y ? 0 : in_x ? 1 : 2;
}

/**
 * How many characters wide a line is. Of two values one above the other the longer counts; what stands before their first digit or
 * sign, such as Ø, stands before both. The painter of the sheet splits them in the same way.
 */
long characters_of(std::string_view line) {
    const auto count = [](std::string_view text) {
        return static_cast<long>(std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
    };
    long all = 0;
    for (std::size_t from = 0; from <= line.size();) {
        const auto end = std::min(line.find(' ', from), line.size());
        const auto word = line.substr(from, end - from);
        const auto over = word.find(tolerance::OVER);
        if (over == std::string_view::npos) {
            all += count(word);
        } else {
            const auto begin = std::min({word.find_first_of("+0123456789."), word.find(MINUS), over});
            all += count(word.substr(0, begin)) +
                   std::max(count(word.substr(begin, over - begin)), count(word.substr(over + std::string_view(tolerance::OVER).size())));
        }
        all += end < line.size() ? 1 : 0;
        from = end + 1;
    }
    return all;
}

} // namespace

Rect label_around(const Point2 &middle, const std::string &text) {
    long longest = 0;
    int lines = 0;
    for (std::size_t from = 0; from <= text.size();) {
        const auto end = std::min(text.find('\n', from), text.size());
        const auto line = text.substr(from, end - from);
        longest = std::max(longest, characters_of(line));
        lines += line.find(tolerance::OVER) == std::string::npos ? 1 : 2; // two values one above the other
        from = end + 1;
    }
    const double width = static_cast<double>(longest) * CHARACTER + 2 * ASIDE, height = lines * (TEXT_HEIGHT + 2 * ABOVE);
    return {.x = middle.x - width / 2, .y = middle.y - height / 2, .width = width, .height = height};
}

Measured turned(Measured measured, int turn) {
    if (measured.form == Form::angle) {
        auto a = way_out(measured.first, measured.centre), b = way_out(measured.second, measured.centre);
        if (turn & 1)
            a = {-a.x, -a.y};
        if (turn & 2)
            b = {-b.x, -b.y};
        measured.start = angle_of(a);
        measured.sweep = full(angle_of(b) - angle_of(a));
        if (measured.sweep > PI) {
            std::swap(measured.first, measured.second);
            measured.start = angle_of(b);
            measured.sweep = 2 * PI - measured.sweep;
        }
        measured.value = measured.sweep;
        return measured;
    }
    if (measured.form != Form::straight || !measured.points || measured.first.empty() || measured.second.empty())
        return measured;
    const auto between = minus(measured.second.front(), measured.first.front());
    if (turn == 1)
        measured.way = {1, 0};
    else if (turn == 2)
        measured.way = {0, 1};
    else if (const double size = length(between); size > 0)
        measured.way = {between.x / size, between.y / size};
    measured.value = std::abs(dot(between, measured.way));
    return measured;
}

std::string label_text(const Measured &measured, const Display &display) {
    const auto shown = [&](double size) { return show_length(size, display).text; };
    const auto main = [&] { return tolerance::with_tolerance(shown(measured.value), measured.tolerance, measured.value, display); };
    const auto more = [&](const Extra &extra) { return tolerance::with_tolerance(shown(extra.value), extra.tolerance, extra.value, display); };
    std::string text = measured.count > 1 ? std::to_string(measured.count) + "X " : std::string();
    switch (measured.form) {
    case Form::straight:
        text += (measured.round ? "\u00D8" : "") + main();
        break;
    case Form::diameter:
        if (measured.more.empty())
            text += "\u00D8" + main();
        else if (measured.more.front().kind == "thread")
            text += measured.more.front().text;
        else
            text += "\u2300" + main(); // the callout of a hole, in the symbols of its standard
        break;
    case Form::radius:
        text += "R" + main();
        break;
    case Form::angle:
        text += tolerance::with_tolerance(sketch::degrees(measured.value), measured.tolerance, amount_of(measured), display, true);
        break;
    }
    for (const auto &extra : measured.more) {
        if (extra.kind == "through")
            text += " THRU";
        else if (extra.kind == "depth")
            text += " \u21A7" + more(extra);
        else if (extra.kind == "counterbore")
            text += "\n\u2334\u2300" + more(extra);
        else if (extra.kind == "countersink")
            text += "\n\u2335\u2300" + more(extra) + " \u00D7 " + sketch::degrees(extra.angle * PI / 180);
    }
    return text;
}

Drawn drawn(const Measured &measured, const Label &label, const OnPaper &paper, const std::string &text) {
    Drawn result;
    result.text = text;
    if (measured.form == Form::straight)
        draw_straight(result, measured, label, paper);
    else if (measured.form == Form::angle)
        draw_angle(result, measured, label, paper);
    else
        draw_round(result, measured, label, paper);
    return result;
}

Put put(const Measured &measured, const Point2 &at, const OnPaper &paper, const Display &display) {
    if (measured.form == Form::straight) {
        if (measured.first.empty() || measured.second.empty())
            return {};
        const int turn = measured.points ? turn_at(measured, at, paper) : 0;
        const auto span = span_of(turned(measured, turn), paper);
        const double level = dot(at, span.up);
        const bool below = level < (span.low + span.high) / 2;
        return {{.along = dot(at, span.way) - (span.from + span.to) / 2, .across = below ? span.low - level : level - span.high, .below = below}, turn};
    }
    const auto centre = paper.at(measured.centre);
    const auto away = minus(at, centre);
    if (measured.form == Form::angle) {
        for (int turn = 0; turn < 4; ++turn) {
            const auto one = turned(measured, turn);
            const double past = full(angle_of(away) - one.start);
            if (past <= one.sweep && one.sweep > 0)
                return {{.along = past / one.sweep, .across = length(away)}, turn};
        }
        return {{.along = 0.5, .across = length(away)}, 0};
    }
    const double rim = measured.radius * paper.scale;
    if (length(away) < rim)
        return {{.along = angle_of(away), .across = length(away) - rim}, 0};
    const double side = away.x >= 0 ? 1 : -1;
    const double reach = SHOULDER + label_around({}, label_text(measured, display)).width / 2;
    const Point2 elbow{away.x - side * reach, away.y};
    if (elbow.x * side <= 0 || length(elbow) < rim) // too near for a shoulder: the leader goes to the nearest place that has one
        return {{.along = angle_of({side * std::max(std::abs(elbow.x), 1e-3), away.y}), .across = std::max(1.0, length(elbow) - rim)}, 0};
    return {{.along = angle_of(elbow), .across = length(elbow) - rim}, 0};
}

json::Object to_json(const Drawn &drawn) {
    json::Array extensions, lines, bows, arrows;
    const auto stroke = [](const Stroke &one) { return json::Value{numbers_json({one.from.x, one.from.y, one.to.x, one.to.y})}; };
    for (const auto &one : drawn.extensions)
        extensions.push_back(stroke(one));
    for (const auto &one : drawn.lines)
        lines.push_back(stroke(one));
    for (const auto &one : drawn.bows)
        bows.push_back({numbers_json({one.centre.x, one.centre.y, one.radius, one.start, one.sweep})});
    for (const auto &one : drawn.arrows)
        arrows.push_back({numbers_json({one.tip.x, one.tip.y, one.way.x, one.way.y})});
    return {{"text", text(drawn.text)},
            {"rect", rect_json(drawn.label)},
            {"height", number(TEXT_HEIGHT)},
            {"extensions", {std::move(extensions)}},
            {"dimensionLines", {std::move(lines)}},
            {"bows", {std::move(bows)}},
            {"arrows", {std::move(arrows)}}};
}

} // namespace core::drawing
