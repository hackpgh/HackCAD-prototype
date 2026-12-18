#include "mark_room.h"

#include <QJsonObject>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

using render::Vec2;

namespace {

constexpr double NONE = std::numeric_limits<double>::infinity();

double apart(const QPointF &a, const QPointF &b) { return std::hypot(a.x() - b.x(), a.y() - b.y()); }
double apart(const Vec2 &a, const Vec2 &b) { return std::hypot(a.x - b.x, a.y - b.y); }

bool isClosed(const QJsonObject &entity, const std::vector<Vec2> &outline) {
    const auto kind = entity[QLatin1String("kind")].toString();
    return kind == QLatin1String("circle") || kind == QLatin1String("ellipse") || (outline.size() > 2 && apart(outline.front(), outline.back()) < 1e-9);
}

/** How long the shortest curve that ends at a point is on screen; infinite when none does. */
double endingAt(const Vec2 &point, const QJsonArray &entities, const SketchSight &sight) {
    double shortest = NONE;
    for (const auto &value : entities) {
        const auto entity = value.toObject();
        const auto outline = outlineOf(entity);
        if (outline.size() < 2 || isClosed(entity, outline))
            continue;
        if (apart(outline.front(), point) < 1e-6 || apart(outline.back(), point) < 1e-6)
            shortest = std::min(shortest, curveOnScreen(entity, sight));
    }
    return shortest;
}

} // namespace

bool MarkRoom::isOut(const QString &key, double length, double goes, double comes) {
    m_asked.insert(key);
    const bool out = m_out.contains(key) ? length < comes : length < goes;
    if (out)
        m_out.insert(key);
    else
        m_out.remove(key);
    return out;
}

double curveOnScreen(const QJsonObject &entity, const SketchSight &sight) {
    const auto outline = outlineOf(entity);
    if (outline.size() < 2)
        return NONE;
    std::vector<QPointF> seen;
    seen.reserve(outline.size());
    for (const auto &point : outline)
        seen.push_back(sight.seen(point));
    if (isClosed(entity, outline)) { // across, at its widest
        double widest = 0;
        for (std::size_t i = 0; i < seen.size(); ++i)
            for (std::size_t j = i + 1; j < seen.size(); j += std::max<std::size_t>(1, seen.size() / 64))
                widest = std::max(widest, apart(seen[i], seen[j]));
        return widest;
    }
    double along = 0;
    for (std::size_t i = 1; i < seen.size(); ++i)
        along += apart(seen[i - 1], seen[i]);
    return along;
}

double shortestCurve(const SketchRow &row, const QJsonArray &entities, const SketchSight &sight) {
    double shortest = NONE;
    for (const auto &item : row.items) {
        const auto entity = entityOf(entities, item.entity);
        if (entity.isEmpty())
            continue;
        const double length = curveOnScreen(entity, sight);
        if (std::isfinite(length)) // a curve, or a named point of it
            shortest = std::min(shortest, length);
        else if (entity.contains(QLatin1String("position"))) // a point of its own
            shortest = std::min(shortest, endingAt(readPoint(entity[QLatin1String("position")]), entities, sight));
    }
    return shortest;
}

double measuredOnScreen(const DimensionShape &shape, const SketchSight &sight) {
    using Form = DimensionShape::Form;
    const auto at = shape.form == Form::Straight ? (shape.from + shape.to) * 0.5 : shape.middle;
    const double pixel = sight.pixel(at); // millimetres
    if (!(pixel > 0))
        return NONE;
    double length = NONE;
    switch (shape.form) {
    case Form::Straight:
        length = std::abs(dot(shape.to - shape.from, shape.way));
        break;
    case Form::Radius:
    case Form::Diameter:
        length = 2 * shape.radius;
        break;
    case Form::Angle:
        for (const auto &[from, to] : shape.sides)
            if (std::abs(to - from) > 1e-9) // a side without a line, as the axis of an angle to the level, does not count
                length = std::min(length, std::abs(to - from));
        break;
    case Form::Arc:
        length = shape.radius * std::abs(shape.sweep);
        break;
    }
    return length / pixel;
}
