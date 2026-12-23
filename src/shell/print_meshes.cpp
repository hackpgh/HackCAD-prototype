#include "print_meshes.h"

#include "detail.h"
#include "hackcad/hc_api.h"

#include <QPainter>
#include <QPainterPath>
#include <QPointF>
#include <QPolygonF>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <vector>

namespace print_meshes {
namespace {

/** Few enough triangles for a picture of a card; the lightest level of a large body has them. */
constexpr std::size_t PICTURE_TRIANGLES = 20000;

render::Vec3 vec(const float (&p)[3]) { return {p[0], p[1], p[2]}; }

void add(std::vector<float> &to, const render::Vec3 &p) {
    to.push_back(static_cast<float>(p.x));
    to.push_back(static_cast<float>(p.y));
    to.push_back(static_cast<float>(p.z));
}

render::Vec3 turned(const Placement &at, const render::Vec3 &d) {
    return {at[0] * d.x + at[1] * d.y + at[2] * d.z, at[3] * d.x + at[4] * d.y + at[5] * d.z, at[6] * d.x + at[7] * d.y + at[8] * d.z};
}

/** The face of each triangle, from the ranges of the body. */
std::vector<std::uint32_t> facesOf(const render::Body &body) {
    std::vector<std::uint32_t> faces(body.triangles.size() / 3, 1);
    for (std::size_t face = 1; face < body.faces.size(); ++face)
        for (std::uint32_t i = body.faces[face].first; i < body.faces[face].first + body.faces[face].count; i += 3)
            faces.at(i / 3) = static_cast<std::uint32_t>(face);
    return faces;
}

/** A body with the lightest level that is light enough for a picture. */
const render::Body &light(const render::Body &body) {
    if (body.triangles.size() / 3 <= PICTURE_TRIANGLES)
        return body;
    for (const auto &level : body.levels())
        if (level.body && level.body->triangles.size() / 3 <= PICTURE_TRIANGLES)
            return *level.body;
    return body.levels().empty() || !body.levels().back().body ? body : *body.levels().back().body;
}

} // namespace

std::optional<Placement> placementOf(const QJsonValue &value) {
    const auto numbers = value.toArray();
    if (numbers.size() != 12)
        return std::nullopt;
    Placement at{};
    for (qsizetype i = 0; i < numbers.size(); ++i) {
        if (!numbers[i].isDouble())
            return std::nullopt;
        at.at(static_cast<std::size_t>(i)) = numbers[i].toDouble();
    }
    return at;
}

render::Vec3 placed(const Placement &at, const render::Vec3 &point) { return turned(at, point) + render::Vec3{at[9], at[10], at[11]}; }

std::shared_ptr<const render::Body> placedBody(const render::Body &body, const Placement &at) {
    std::vector<float> positions, normals, lines;
    positions.reserve(body.vertices.size() * 3);
    normals.reserve(body.vertices.size() * 3);
    for (const auto &vertex : body.vertices) {
        add(positions, placed(at, vec(vertex.position)));
        add(normals, turned(at, vec(vertex.normal)));
    }
    const auto faces = facesOf(body);
    std::vector<std::uint32_t> starts{0}, edges;
    for (std::size_t edge = 1; edge < body.edges.size(); ++edge)
        for (std::uint32_t i = body.edges[edge].first; i < body.edges[edge].first + body.edges[edge].count; ++i) {
            const auto &segment = body.segments.at(i);
            add(lines, placed(at, vec(segment.from)));
            add(lines, placed(at, vec(segment.to)));
            starts.push_back(static_cast<std::uint32_t>(lines.size() / 3));
            edges.push_back(static_cast<std::uint32_t>(edge));
        }
    return std::make_shared<const render::Body>(hc_mesh{body.vertices.size(), positions.data(), normals.data(), faces.size(),
                                                         body.triangles.data(), faces.data(), edges.size(), starts.data(), edges.data(),
                                                         lines.data()});
}

std::shared_ptr<const render::Body> surfaceOf(const QJsonArray &triangles, const QJsonArray &lines, const render::Vec3 &lift) {
    const auto point = [&lift](const QJsonArray &numbers, qsizetype n) {
        return render::Vec3{numbers[n * 3].toDouble(), numbers[n * 3 + 1].toDouble(), numbers[n * 3 + 2].toDouble()} + lift;
    };
    std::vector<float> positions, normals, linePoints;
    std::vector<std::uint32_t> corners, faces, starts{0}, edges;
    for (qsizetype t = 0; t + 2 < triangles.size() / 3; t += 3) {
        const auto a = point(triangles, t), b = point(triangles, t + 1), c = point(triangles, t + 2);
        const auto normal = render::normalized(render::cross(b - a, c - a));
        for (const auto &p : {a, b, c}) {
            corners.push_back(static_cast<std::uint32_t>(positions.size() / 3));
            add(positions, p);
            add(normals, normal);
        }
        faces.push_back(1);
    }
    for (qsizetype n = 0; n + 1 < lines.size() / 3; n += 2) {
        add(linePoints, point(lines, n));
        add(linePoints, point(lines, n + 1));
        starts.push_back(static_cast<std::uint32_t>(linePoints.size() / 3));
        edges.push_back(static_cast<std::uint32_t>(edges.size() + 1)); // one edge each: a line per edge is kept
    }
    if (faces.empty() && edges.empty())
        return nullptr;
    return std::make_shared<const render::Body>(hc_mesh{positions.size() / 3, positions.data(), normals.data(), faces.size(), corners.data(),
                                                         faces.data(), edges.size(), starts.data(), edges.data(), linePoints.data()});
}

QImage standingPicture(const render::Body &body, const Placement &at, QSize size, const QColor &colour, const QColor &bed) {
    const auto &shown = light(body);
    std::vector<QPointF> points; // seen from the front: x to the right, z up
    points.reserve(shown.vertices.size());
    double left = std::numeric_limits<double>::max(), right = -left, top = -left;
    for (const auto &vertex : shown.vertices) {
        const auto p = placed(at, vec(vertex.position));
        points.emplace_back(p.x, p.z);
        left = std::min(left, p.x);
        right = std::max(right, p.x);
        top = std::max(top, p.z);
    }
    QImage picture(size, QImage::Format_ARGB32_Premultiplied);
    picture.fill(Qt::transparent);
    if (points.empty())
        return picture;
    const double margin = 4, scale = std::min((size.width() - 2 * margin) / std::max(right - left, 1e-3),
                                              (size.height() - 2 * margin - 2) / std::max(top, 1e-3));
    const auto toPicture = [&](const QPointF &p) {
        return QPointF(size.width() / 2.0 + (p.x() - (left + right) / 2) * scale, size.height() - margin - 2 - p.y() * scale);
    };
    QPainter painter(&picture);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(bed, 2));
    painter.drawLine(QPointF(margin / 2, size.height() - margin - 1), QPointF(size.width() - margin / 2, size.height() - margin - 1));
    QPainterPath outline;
    outline.setFillRule(Qt::WindingFill);
    for (std::size_t i = 0; i + 2 < shown.triangles.size(); i += 3)
        outline.addPolygon(QPolygonF({toPicture(points[shown.triangles[i]]), toPicture(points[shown.triangles[i + 1]]),
                                      toPicture(points[shown.triangles[i + 2]])}));
    painter.setPen(Qt::NoPen);
    painter.setBrush(colour);
    painter.drawPath(outline);
    return picture;
}

} // namespace print_meshes
