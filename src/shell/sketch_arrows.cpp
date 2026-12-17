#include "sketch_arrows.h"

#include "drawing.h"
#include "interface_scale.h"
#include "sketch_geometry.h"
#include "theme.h"

#include <QHash>
#include <QJsonObject>
#include <QLineF>
#include <QRectF>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

using render::Vec2;

namespace {

// All in pixels at 100 %.
constexpr double LENGTH = 44, SHAFT = 3, HEAD = 12, HEAD_WIDTH = 12;
constexpr double GAP = 10;    ///< Between an arrow and what it is about.
constexpr double EDGE = 4;    ///< To the sides of the view.
constexpr double CLEAR = 3;   ///< To marks and other arrows.
constexpr double RADIUS = 26; ///< Of a curved arrow.
constexpr double BEND = 1.15; ///< Half of its angle, with the heads, in radians.

double dot(const QPointF &a, const QPointF &b) { return QPointF::dotProduct(a, b); }
double size(const QPointF &a) { return std::hypot(a.x(), a.y()); }
QPointF across(const QPointF &a) { return {-a.y(), a.x()}; }

/** The part of a line that is in a rectangle; nothing when that is none. */
std::optional<QLineF> clipped(const QLineF &line, const QRectF &to) {
    double first = 0, last = 1;
    const auto d = line.p2() - line.p1();
    for (const auto &[step, room] : {std::pair{-d.x(), line.x1() - to.left()}, {d.x(), to.right() - line.x1()}, {-d.y(), line.y1() - to.top()},
                                     {d.y(), to.bottom() - line.y1()}}) {
        if (step == 0) {
            if (room < 0)
                return {};
        } else if (step < 0) {
            first = std::max(first, room / step);
        } else {
            last = std::min(last, room / step);
        }
    }
    return first > last ? std::nullopt : std::optional(QLineF(line.pointAt(first), line.pointAt(last)));
}

bool crosses(const QPolygonF &shape, const QPolygonF &line) {
    const auto box = shape.boundingRect();
    for (qsizetype i = 0; i + 1 < line.size(); ++i)
        if (const auto part = clipped({line[i], line[i + 1]}, box)) {
            if (shape.containsPoint(part->p1(), Qt::OddEvenFill) || shape.containsPoint(part->p2(), Qt::OddEvenFill))
                return true;
            for (qsizetype j = 0; j < shape.size(); ++j)
                if (QPointF at; part->intersects({shape[j], shape[(j + 1) % shape.size()]}, &at) == QLineF::BoundedIntersection)
                    return true;
        }
    return false;
}

/** Where an arrow can stand, beside a shape or a part of it. */
struct Place {
    QPolygonF shape;
    QPointF from, to;
};

Place straight(const QPointF &middle, const QPointF &way) {
    const auto side = across(way);
    const double half = scaled(LENGTH) / 2, neck = half - scaled(HEAD), thin = scaled(SHAFT) / 2, wide = scaled(HEAD_WIDTH) / 2;
    const auto at = [&](double along, double out) { return middle + way * along + side * out; };
    return {{{at(half, 0), at(neck, wide), at(neck, thin), at(-neck, thin), at(-neck, wide), at(-half, 0), at(-neck, -wide), at(-neck, -thin),
              at(neck, -thin), at(neck, -wide)}},
            at(-half, 0),
            at(half, 0)};
}

Place curved(const QPointF &pivot, double radius, double towards) {
    const double bend = scaled(RADIUS) * BEND / radius, head = scaled(HEAD) / radius;
    const double thin = scaled(SHAFT) / 2, wide = scaled(HEAD_WIDTH) / 2;
    const auto at = [&](double angle, double out) {
        return pivot + QPointF(std::cos(towards + angle), std::sin(towards + angle)) * (radius + out);
    };
    constexpr int STEPS = 12;
    const double neck = bend - head;
    QPolygonF shape{at(-bend, 0), at(-neck, wide)};
    for (int i = 0; i <= STEPS; ++i)
        shape << at(-neck + 2 * neck * i / STEPS, thin);
    shape << at(neck, wide) << at(bend, 0) << at(neck, -wide);
    for (int i = STEPS; i >= 0; --i)
        shape << at(-neck + 2 * neck * i / STEPS, -thin);
    shape << at(-neck, -wide);
    return {shape, at(-bend, 0), at(bend, 0)};
}

/** The shapes of a sketch as they are in the view, worked out when they are asked for. */
class Seen {
public:
    Seen(const SketchState &sketch, const SketchSight &sight) : m_sight(sight) {
        for (const auto &value : sketch.entities)
            m_entities.insert(value[QLatin1String("id")].toString(), value.toObject());
    }

    const QJsonObject entity(const QString &id) const { return m_entities.value(id); }
    const QPolygonF &line(const QString &id) {
        auto found = m_lines.find(id);
        if (found == m_lines.end()) {
            QPolygonF line;
            const auto shape = entity(id);
            for (const auto &point : outlineOf(shape))
                line << m_sight.seen(point);
            if (line.isEmpty() && shape.contains(QLatin1String("position")))
                line << m_sight.seen(readPoint(shape[QLatin1String("position")]));
            found = m_lines.insert(id, line);
        }
        return *found;
    }
    /** Whether a shape lies under an arrow. */
    bool isUnder(const QPolygonF &arrow) {
        const auto ids = m_entities.keys();
        return std::any_of(ids.begin(), ids.end(), [&](const QString &id) { return crosses(arrow, line(id)); });
    }

private:
    const SketchSight &m_sight;
    QHash<QString, QJsonObject> m_entities;
    QHash<QString, QPolygonF> m_lines;
};

} // namespace

SketchArrows::SketchArrows(const SketchRules &rules, const SketchPicks &picks, const SketchMarks &marks, Viewport &viewport, QObject *parent)
    : QObject(parent), m_rules(rules), m_picks(picks), m_marks(marks), m_viewport(viewport) {
    viewport.addLayer(*this, Rank::SketchMarks);
}

/** The point that something turns about. It goes along while the thing is dragged, and the rules are read when that is over. */
Vec2 SketchArrows::pivotOf(const SketchTarget &target, const SketchDirection &turn) {
    const auto key = target.entities.value(0);
    if (m_picks.isDragging()) {
        const auto known = m_pivots.constFind(key);
        return known == m_pivots.cend() ? turn.at : placeOf(m_sketch->entities, known->entity, known->at).value_or(turn.at);
    }
    for (const auto &id : target.around)
        for (const auto &spot : spotsOf(entityOf(m_sketch->entities, id)))
            if (std::hypot(spot.place.x - turn.at.x, spot.place.y - turn.at.y) < 1e-6) {
                m_pivots.insert(key, {spot.entity, spot.at});
                return turn.at;
            }
    return turn.at;
}

void SketchArrows::draw(render::View &view, const ViewColours &colours) {
    m_arrows.clear();
    if (!m_picks.isDragging())
        m_pivots.clear();
    if (!m_sketch || m_picks.items().isEmpty())
        return;
    const SketchSight sight(m_viewport.camera(), {double(m_viewport.width()), double(m_viewport.height())}, m_sketch->place);
    const double margin = scaled(EDGE), clear = scaled(CLEAR), gap = scaled(GAP), wide = scaled(HEAD_WIDTH) / 2;
    const auto room = QRectF(m_viewport.rect()).adjusted(margin, margin, -margin, -margin);
    Seen seen(*m_sketch, sight);

    const auto isAllowed = [&](const QPolygonF &shape) {
        const auto box = shape.boundingRect();
        const auto hits = [&](const QRectF &other) { return crosses(shape, QPolygonF(other.adjusted(-clear, -clear, clear, clear))); };
        return room.contains(box) && std::none_of(shape.begin(), shape.end(), [&](const QPointF &at) { return m_viewport.isOnCorner(at); }) &&
               std::none_of(m_marks.marks().begin(), m_marks.marks().end(), [&](const auto &mark) { return hits(mark.box); }) &&
               std::none_of(m_arrows.begin(), m_arrows.end(), [&](const Arrow &arrow) { return hits(arrow.shape.boundingRect()); });
    };
    /** Takes the first place that is free, or else one over another shape; none when marks are everywhere. */
    const auto put = [&](const QStringList &entities, bool isTurn, const std::vector<Place> &places) {
        const Place *second = nullptr;
        for (const auto &place : places)
            if (isAllowed(place.shape)) {
                if (!seen.isUnder(place.shape)) {
                    m_arrows.push_back({entities, isTurn, place.from, place.to, place.shape});
                    return;
                }
                second = second ? second : &place;
            }
        if (second)
            m_arrows.push_back({entities, isTurn, second->from, second->to, second->shape});
    };

    const auto show = [&](const SketchTarget &target) {
        QRectF box; // of what is in sight
        QPointF along; // an edge that is straight goes this way
        const auto add = [&](const QLineF &line) {
            const auto part = QRectF(QPointF(std::min(line.x1(), line.x2()), std::min(line.y1(), line.y2())),
                                     QPointF(std::max(line.x1(), line.x2()), std::max(line.y1(), line.y2())));
            box = box.isNull() ? part.adjusted(-0.5, -0.5, 0.5, 0.5) : QRectF(QPointF(std::min(box.left(), part.left()), std::min(box.top(), part.top())),
                                                  QPointF(std::max(box.right(), part.right()), std::max(box.bottom(), part.bottom())));
        };
        for (const auto &id : target.entities) {
            const auto &line = seen.line(id);
            if (line.size() == 1 && room.contains(line[0]))
                add({line[0], line[0]});
            for (qsizetype i = 0; i + 1 < line.size(); ++i)
                if (const auto part = clipped({line[i], line[i + 1]}, room))
                    add(*part);
            if (target.entities.size() == 1 && line.size() == 2 && size(line[1] - line[0]) > 1)
                along = (line[1] - line[0]) / size(line[1] - line[0]);
        }
        if (box.isNull())
            return;
        const auto middle = box.center();
        QRectF all;
        for (const auto &id : target.around)
            all |= seen.line(id).boundingRect().adjusted(0, 0, 0.01, 0.01);
        const auto reach = [&](const QPointF &way) { // how far it goes from the middle
            return along.isNull() ? (std::abs(way.x()) * box.width() + std::abs(way.y()) * box.height()) / 2 : 0.0;
        };
        for (const auto &way : target.moves) {
            std::vector<Place> places;
            if (way.kind == SketchDirection::Kind::Turn) {
                const auto about = pivotOf(target, way);
                const auto pivot = sight.seen(about);
                if (!sight.under(pivot))
                    continue;
                auto out = pivot - middle;
                const double away = size(out);
                out = away < 1 ? QPointF(std::numbers::sqrt2 / 2, -std::numbers::sqrt2 / 2) : out / away;
                const double radius = scaled(RADIUS);
                const double wanted = reach(out) + gap + wide; // from the middle to the arc
                const bool isFar = along.isNull() ? away > wanted + radius : away > QLineF(middle, box.topLeft()).length() + radius;
                for (const double more : {0.0, 16.0, 32.0, 48.0})
                    for (const double turned : {0.0, 0.7, -0.7, 1.4, -1.4}) {
                        const double towards = std::atan2(out.y(), out.x()) + turned;
                        if (isFar) { // beside the shape, bent about that point
                            const double step = wanted + scaled(more);
                            places.push_back(curved(middle + (turned == 0 ? -out : QPointF(-std::cos(towards), -std::sin(towards))) * (step - radius), radius,
                                                    towards + std::numbers::pi));
                        } else {
                            places.push_back(curved(pivot, radius + scaled(more), towards));
                        }
                    }
                put(target.entities, true, places);
                continue;
            }
            const auto centre = sight.under(middle);
            if (!centre)
                continue; // seen from the side
            const double step = 10 * sight.pixel(*centre);
            auto to = sight.seen(*centre + way.at * step) - sight.seen(*centre);
            if (size(to) < 1)
                continue; // it goes away from who looks
            to = to / size(to);
            QPointF side = across(to); // where it stands: above, or at the right
            if (!along.isNull()) {
                side = across(along);
                if (const auto from = middle - all.center(); std::abs(dot(side, from)) > 1) {
                    if (dot(side, from) < 0)
                        side = -side;
                } else if (side.y() > 1e-6 || (std::abs(side.y()) <= 1e-6 && side.x() < 0)) {
                    side = -side;
                }
            } else if (std::abs(side.y()) > std::abs(side.x()) ? side.y() > 0 : side.x() < 0) {
                side = -side;
            }
            const double thick = std::abs(dot(to, side)) * scaled(LENGTH) / 2 + std::abs(dot(across(to), side)) * wide; // half of it, that way
            const auto next = across(side);
            for (const double more : {0.0, 24.0, 48.0, 72.0})
                for (const double sign : {1.0, -1.0})
                    for (const double shift : {0.0, 44.0, -44.0, 88.0, -88.0})
                        places.push_back(straight(middle + side * sign * (reach(side) + gap + thick + scaled(more)) + next * scaled(shift), to));
            for (const double sign : {1.0, -1.0}) // the shape fills the view
                for (const double shift : {0.0, 44.0, -44.0, 88.0, -88.0})
                    places.push_back(straight(middle + side * sign * std::max(0.0, reach(side) - gap - thick) + next * scaled(shift), to));
            put(target.entities, false, places);
        }
    };
    const auto targets = targetsOf(m_rules, m_picks.items());
    for (auto target = targets.crbegin(); target != targets.crend() && m_arrows.size() < MOST; ++target)
        for (const auto &part : movingPartsOf(m_rules, *target))
            if (m_arrows.size() + std::size_t(part.moves.size()) <= MOST)
                show(part);

    render::Drawing drawing(m_sketch->place);
    for (const auto &arrow : m_arrows) {
        std::vector<Vec2> outline;
        for (const auto &corner : arrow.shape)
            if (const auto at = sight.under(corner))
                outline.push_back(*at);
        if (outline.size() == std::size_t(arrow.shape.size()))
            drawing.fill(outline);
    }
    const auto &c = colours.sketchFree;
    if (auto body = drawing.body())
        view.layers.push_back({.body = std::move(body), .fill = render::Colour{c.redF(), c.greenF(), c.blueF(), c.alphaF()}, .line = {}, .over = true});
}
