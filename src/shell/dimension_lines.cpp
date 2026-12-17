#include "dimension_lines.h"

#include "interface_scale.h"

#include <QJsonObject>
#include <QLineF>
#include <QPointF>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

using render::Vec2;
using Form = DimensionShape::Form;

namespace {

// In pixels at 100 %.
constexpr double CLEAR = 3;      ///< From a shape to its extension line.
constexpr double PAST = 6;       ///< How far that goes on behind the dimension line.
constexpr double FIRST = 28;     ///< From the shapes to the first dimension line,
constexpr double NEXT = 22;      ///< and from there to the next one.
constexpr double ARROW = 8;      ///< How long an arrow is,
constexpr double ARROW_HALF = 3.2; ///< and half as wide.
constexpr double TIGHT = 40;     ///< Between two arrows that point outwards; with less room they stand outside.
constexpr double TAIL = 16;      ///< The line behind an arrow that stands outside.
constexpr double CROSS = 4;      ///< The mark in a centre: from its middle to its ends.
constexpr double DASH = 5;
constexpr double APART = 4;      ///< Between an upright dimension line and its label beside it.
constexpr double FAR = 160;      ///< The longest extension line that a size gets by itself.
constexpr double TURN = 2 * std::numbers::pi;

Vec2 left(const Vec2 &way) { return {-way.y, way.x}; }
Vec2 towards(double angle) { return {std::cos(angle), std::sin(angle)}; }
double angleOf(const Vec2 &way) { return std::atan2(way.y, way.x); }
/** The same angle between 0 and a whole turn. */
double wrapped(double angle) {
    const double rest = std::fmod(angle, TURN);
    return rest < 0 ? rest + TURN : rest;
}

/** How many mm of the sketch some pixels at 100 % are. */
class Pixels {
public:
    Pixels(const SketchSight &sight, const Vec2 &at) : m_pixel(sight.pixel(at)) {}
    double operator()(double pixels) const { return scaled(pixels) * m_pixel; }

private:
    double m_pixel;
};

/** Whether a straight piece goes through a box. */
bool crosses(const QRectF &box, const QPointF &a, const QPointF &b) {
    double from = 0, to = 1;
    const auto cut = [&](double start, double by, double low, double high) {
        if (std::abs(by) < 1e-9)
            return start >= low && start <= high;
        const double one = (low - start) / by, other = (high - start) / by;
        from = std::max(from, std::min(one, other));
        to = std::min(to, std::max(one, other));
        return from <= to;
    };
    return cut(a.x(), b.x() - a.x(), box.left(), box.right()) && cut(a.y(), b.y() - a.y(), box.top(), box.bottom());
}

QRectF boxAt(const Vec2 &at, const QSizeF &label, const SketchSight &sight) {
    return {sight.seen(at) - QPointF(label.width() / 2, label.height() / 2), label};
}

/** Lays out the parts of a dimension. */
class Pen {
public:
    Pen(DimensionPieces &pieces, const Pixels &px) : m_pieces(pieces), m_px(px) {}

    void line(const std::vector<Vec2> &points) { m_pieces.lines.push_back(points); }
    void dashes(const std::vector<Vec2> &points) { m_pieces.dashes.push_back(points); }
    /** An arrow whose point is in a place. */
    void arrow(const Vec2 &tip, const Vec2 &way) {
        const auto back = tip - way * m_px(ARROW), aside = left(way) * m_px(ARROW_HALF);
        m_pieces.arrows.push_back({tip, back + aside, back - aside});
    }
    void arc(const Vec2 &middle, double radius, double from, double by) {
        if (std::abs(by) < 1e-9)
            return;
        const auto points = render::arc_points(middle, {radius, 0}, radius, from, by);
        line(points);
    }
    /** The line of a distance from a shape to a little behind the dimension line. */
    void extension(const Vec2 &from, const Vec2 &to) {
        const auto way = to - from;
        const double distant = length(way);
        if (distant <= m_px(CLEAR))
            return;
        const auto one = way * (1 / distant);
        line({from + one * m_px(CLEAR), to + one * m_px(PAST)});
    }

private:
    DimensionPieces &m_pieces;
    const Pixels &m_px;
};

void drawStraight(Pen &pen, const DimensionShape &shape, const Vec2 &at, const Pixels &px) {
    const auto &way = shape.way;
    const auto across = left(way);
    const double away = dot(at, across);
    const auto onLine = [&](const Vec2 &point) { return way * dot(point, way) + across * away; };
    const auto a = onLine(shape.from), b = onLine(shape.to);
    pen.extension(shape.from, a);
    pen.extension(shape.to, b);
    const double one = dot(a, way), other = dot(b, way), label = dot(at, way);
    const double low = std::min(one, other), high = std::max(one, other);
    const bool isTight = high - low < px(TIGHT);
    const double before = isTight ? px(TAIL) : 0;
    const auto place = [&](double along) { return way * along + across * away; };
    pen.line({place(std::min(low - before, label)), place(std::max(high + before, label))});
    pen.arrow(place(low), isTight ? way : way * -1);
    pen.arrow(place(high), isTight ? way * -1 : way);
}

void drawRound(Pen &pen, const DimensionShape &shape, const Vec2 &at, const Pixels &px) {
    const double out = length(at - shape.middle);
    const auto way = out > 1e-9 ? (at - shape.middle) * (1 / out) : towards(shape.start + shape.sweep / 2);
    const double radius = shape.radius;
    const bool isRadius = shape.form == Form::Radius;
    const bool isTight = radius * (isRadius ? 1 : 2) < px(TIGHT);
    const double behind = isTight ? px(TAIL) : 0;
    for (const auto &cross : {Vec2{1, 0}, Vec2{0, 1}})
        pen.line({shape.middle - cross * px(CROSS), shape.middle + cross * px(CROSS)});
    pen.line({isRadius ? shape.middle : shape.middle - way * (radius + behind), shape.middle + way * std::max(out, radius + behind)});
    pen.arrow(shape.middle + way * radius, isTight ? way * -1 : way);
    if (!isRadius)
        pen.arrow(shape.middle - way * radius, isTight ? way : way * -1);
    if (isRadius && shape.sweep < TURN - 1e-6) // thin dashes from the centre to where the arc meets its neighbours (R-SKT-032 C5)
        for (const double end : {shape.start, shape.start + shape.sweep})
            pen.dashes({shape.middle, shape.middle + towards(end) * radius});
    if (shape.sweep < TURN - 1e-6) { // the arc goes on to where the arrow is
        const double beyond = wrapped(angleOf(way) - shape.start);
        if (beyond > shape.sweep) {
            const double after = beyond - shape.sweep, before = TURN - beyond;
            if (after <= before)
                pen.arc(shape.middle, radius, shape.start + shape.sweep, after);
            else
                pen.arc(shape.middle, radius, shape.start, -before);
        }
    }
}

/** The line of an angle or of the length of an arc, with its arrows. */
void drawBent(Pen &pen, const DimensionShape &shape, const Vec2 &at, const Pixels &px) {
    const double radius = std::max(length(at - shape.middle), px(ARROW));
    const double last = shape.start + shape.sweep;
    if (shape.form == Form::Arc) {
        for (const double end : {shape.start, last})
            pen.extension(shape.middle + towards(end) * shape.radius, shape.middle + towards(end) * radius);
    } else {
        const double ends[] = {shape.start, last};
        for (std::size_t i = 0; i < shape.sides.size() && i < 2; ++i) {
            const auto way = towards(ends[i]);
            const auto [from, to] = shape.sides[i];
            const double past = radius + px(PAST);
            if (past > to)
                pen.dashes({shape.middle + way * (to + (to > 0 ? px(CLEAR) : 0)), shape.middle + way * past});
            else if (radius < from)
                pen.dashes({shape.middle + way * std::max(0.0, radius - px(PAST)), shape.middle + way * (from - px(CLEAR))});
        }
    }
    const bool isTight = radius * shape.sweep < px(TIGHT);
    const double behind = isTight ? px(TAIL) / radius : 0;
    const double place = wrapped(angleOf(at - shape.middle) - shape.start); // of the label
    double before = behind, after = behind;
    if (place > shape.sweep) { // the line goes on to it
        if (place - shape.sweep <= TURN - place)
            after = std::max(after, place - shape.sweep);
        else
            before = std::max(before, TURN - place);
    }
    pen.arc(shape.middle, radius, shape.start - before, std::min(shape.sweep + before + after, TURN));
    const auto point = [&](double angle, bool onwards) { // the arrow lies along the line, not along its tangent at the tip
        const double turn = (onwards ? -1 : 1) * px(ARROW) / radius / 2;
        pen.arrow(shape.middle + towards(angle) * radius, left(towards(angle + turn)) * (onwards ? 1 : -1));
    };
    point(shape.start, isTight);
    point(last, !isTight);
}

} // namespace

DimensionShape readDimension(const QJsonValue &drawn) {
    DimensionShape shape;
    const auto form = drawn[QLatin1String("form")].toString();
    shape.form = form == QLatin1String("radius")     ? Form::Radius
                 : form == QLatin1String("diameter") ? Form::Diameter
                 : form == QLatin1String("angle")    ? Form::Angle
                 : form == QLatin1String("arc")      ? Form::Arc
                                                     : Form::Straight;
    shape.rule = drawn[QLatin1String("rule")].toString();
    shape.text = drawn[QLatin1String("text")].toString();
    shape.driving = drawn[QLatin1String("driving")].toBool(true);
    const auto point = [&](const char *name) { return readPoint(drawn[QLatin1String(name)]); };
    if (shape.form == Form::Straight) {
        shape.from = point("from");
        shape.to = point("to");
        shape.way = point("way");
    } else {
        shape.middle = point("middle");
        shape.radius = drawn[QLatin1String("radius")].toDouble();
        shape.start = drawn[QLatin1String("start")].toDouble();
        shape.sweep = drawn[QLatin1String("sweep")].toDouble();
        for (const auto &side : drawn[QLatin1String("sides")].toArray())
            shape.sides.push_back({side[0].toDouble(), side[1].toDouble()});
    }
    if (!drawn[QLatin1String("at")].isUndefined())
        shape.at = point("at");
    return shape;
}

DimensionRoom::DimensionRoom(const QJsonArray &entities, const SketchSight &sight) {
    std::optional<std::array<Vec2, 2>> around;
    for (const auto &value : entities) {
        const auto points = outlineOf(value.toObject());
        if (points.empty())
            continue;
        Outline outline;
        outline.points.reserve(points.size());
        QPointF low = sight.seen(points[0]), high = low;
        for (const auto &point : points) {
            const auto seen = sight.seen(point);
            outline.points.push_back(seen);
            low = {std::min(low.x(), seen.x()), std::min(low.y(), seen.y())};
            high = {std::max(high.x(), seen.x()), std::max(high.y(), seen.y())};
            if (!around)
                around = {point, point};
            auto &[least, most] = *around;
            least = {std::min(least.x, point.x), std::min(least.y, point.y)};
            most = {std::max(most.x, point.x), std::max(most.y, point.y)};
        }
        outline.box = QRectF(low, high);
        m_outlines.push_back(std::move(outline));
    }
    if (around) {
        const auto &[low, high] = *around;
        m_corners = {low, {high.x, low.y}, high, {low.x, high.y}};
    }
}

bool DimensionRoom::isFree(const QRectF &box) const {
    return std::none_of(m_taken.begin(), m_taken.end(), [&](const QRectF &other) { return other.intersects(box); });
}

bool DimensionRoom::isOnShape(const QRectF &box) const {
    for (const auto &outline : m_outlines) {
        const auto &around = outline.box; // which has no area for a level line, so QRectF::intersects() would say no
        if (around.left() > box.right() || around.right() < box.left() || around.top() > box.bottom() || around.bottom() < box.top())
            continue;
        for (std::size_t i = 1; i < outline.points.size(); ++i)
            if (crosses(box, outline.points[i - 1], outline.points[i]))
                return true;
    }
    return false;
}

bool DimensionRoom::isFree(const Line &line, double apart) const {
    return std::none_of(m_lines.begin(), m_lines.end(), [&](const Line &other) {
        return std::abs(line.way.x * other.way.y - line.way.y * other.way.x) < 1e-6 && std::abs(line.away - other.away) < apart &&
               line.low < other.high && other.low < line.high;
    });
}

std::optional<std::array<double, 2>> DimensionRoom::reach(const Vec2 &way) const {
    if (m_corners.empty())
        return {};
    std::array<double, 2> out{dot(m_corners[0], way), dot(m_corners[0], way)};
    for (const auto &corner : m_corners) {
        out[0] = std::min(out[0], dot(corner, way));
        out[1] = std::max(out[1], dot(corner, way));
    }
    return out;
}

Vec2 besideLine(const DimensionShape &shape, const Vec2 &at, const QSizeF &label, const SketchSight &sight) {
    if (shape.form != Form::Straight)
        return {};
    const auto base = (shape.from + shape.to) * 0.5;
    const double pixel = sight.pixel(base);
    const auto seen = sight.seen(base + shape.way * (10 * pixel)) - sight.seen(base);
    if (std::abs(seen.x()) > 0.1 * std::hypot(seen.x(), seen.y()))
        return {}; // the text breaks the line
    const auto across = left(shape.way);
    const double side = dot(at - base, across) < 0 ? -1 : 1;
    return across * (side * (label.width() / 2 + scaled(APART)) * pixel);
}

Vec2 labelPlace(const DimensionShape &shape, const QSizeF &label, const SketchSight &sight, DimensionRoom &room) {
    const auto base = shape.form == Form::Straight ? (shape.from + shape.to) * 0.5 : shape.middle;
    const Pixels px(sight, base);
    const auto across = left(shape.way);
    const auto lineAt = [&](const Vec2 &at) {
        const double a = dot(shape.from, shape.way), b = dot(shape.to, shape.way), c = dot(at, shape.way);
        return DimensionRoom::Line{shape.way, dot(at - besideLine(shape, at, label, sight), across), std::min({a, b, c}), std::max({a, b, c})};
    };
    const auto take = [&](const Vec2 &at) {
        room.take(boxAt(at, label, sight));
        if (shape.form == Form::Straight)
            room.take(lineAt(at));
        return at;
    };
    if (shape.at)
        return take(*shape.at);

    std::vector<Vec2> places; // the best ones first
    constexpr int STEPS = 12;
    if (shape.form == Form::Straight) {
        const double middle = dot(base, shape.way), low = std::min(dot(shape.from, across), dot(shape.to, across)),
                     high = std::max(dot(shape.from, across), dot(shape.to, across));
        const bool isLevel = std::abs(shape.way.y) < 1e-6, isUpright = std::abs(shape.way.x) < 1e-6;
        const auto reach = room.reach(across).value_or(std::array{low, high});
        const double below = low - reach[0], above = reach[1] - high;
        const double tie = px(1);
        const bool isAbove = std::abs(below - above) < tie ? !isLevel : above < below;
        const bool isFar = !(isLevel || isUpright) || std::min(below, above) > px(FAR);
        const double from = isAbove ? (isFar ? high : reach[1]) : (isFar ? low : reach[0]);
        for (int i = 0; i < STEPS; ++i) { // where the line goes; the label stands beside an upright one, further out
            const auto line = shape.way * middle + across * (from + (isAbove ? 1 : -1) * px(FIRST + i * NEXT));
            places.push_back(line + besideLine(shape, line, label, sight));
        }
    } else if (shape.form == Form::Angle) {
        const double wide = std::sin(std::min(shape.sweep, std::numbers::pi) / 2);
        const double room0 = std::min((label.width() / 2 + scaled(6.0)) / std::max(wide, 0.1), scaled(110.0)) / scaled(1.0);
        for (int i = 0; i < STEPS; ++i)
            places.push_back(shape.middle + towards(shape.start + shape.sweep / 2) * px(std::max(FIRST + 6, room0) + i * NEXT));
    } else {
        const bool isWhole = shape.sweep > TURN - 1e-6;
        const double first = isWhole ? std::numbers::pi / 4 : shape.start + shape.sweep / 2;
        for (int i = 0; i < STEPS; ++i)
            for (const double turn : {0.0, 0.5, 1.5, 1.0})
                if (turn == 0 || isWhole)
                    places.push_back(shape.middle + towards(first + turn * std::numbers::pi) * (shape.radius + px(FIRST + i * NEXT)));
    }
    const auto isLineFree = [&](const Vec2 &at) { return shape.form != Form::Straight || room.isFree(lineAt(at), px(NEXT) * 0.9); };
    for (const bool mayTouch : {false, true})
        for (const auto &at : places)
            if (const auto box = boxAt(at, label, sight); room.isFree(box) && (mayTouch || (isLineFree(at) && !room.isOnShape(box))))
                return take(at);
    return take(places.front());
}

DimensionPieces piecesOf(const DimensionShape &shape, const Vec2 &line, const SketchSight &sight) {
    const Pixels px(sight, shape.form == Form::Straight ? shape.from : shape.middle);
    DimensionPieces pieces;
    Pen pen(pieces, px);
    if (shape.form == Form::Straight)
        drawStraight(pen, shape, line, px);
    else if (shape.form == Form::Radius || shape.form == Form::Diameter)
        drawRound(pen, shape, line, px);
    else
        drawBent(pen, shape, line, px);
    return pieces;
}

void drawDimension(render::Drawing &drawing, const DimensionShape &shape, const Vec2 &line, const SketchSight &sight, bool dashed) {
    const auto pieces = piecesOf(shape, line, sight);
    const double dash = scaled(DASH) * sight.pixel(shape.form == Form::Straight ? shape.from : shape.middle);
    for (const auto &points : pieces.lines)
        if (dashed)
            drawing.dashed(points, dash);
        else
            drawing.line(points);
    for (const auto &points : pieces.dashes)
        drawing.dashed(points, dash);
    for (const auto &[tip, one, other] : pieces.arrows)
        drawing.fill({tip, one, other});
}
