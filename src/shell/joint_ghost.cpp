#include "joint_ghost.h"

#include "drawing.h"
#include "ghosts.h"
#include "renderer.h"

#include <hackcad/hc_library.h>

#include <QColor>
#include <QJsonObject>
#include <QJsonValue>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <numbers>
#include <tuple>
#include <vector>

namespace {

using namespace Qt::StringLiterals;
using render::Vec3;

constexpr int SIDES = 24; ///< Of a round bar.

/** Collects the flat faces of straight pieces for a mesh, and their edges. */
struct Shapes {
    std::vector<float> points, normals;
    std::vector<std::uint32_t> triangles, faces;
    render::Lines edges;

    /** A flat face with corners in turn; it is seen from both sides. */
    void face(const std::vector<Vec3> &corners) {
        const auto normal = render::normalized(render::cross(corners[1] - corners[0], corners[2] - corners[0]));
        const auto start = std::uint32_t(points.size() / 3);
        for (const auto &corner : corners) {
            for (const double value : {corner.x, corner.y, corner.z})
                points.push_back(float(value));
            for (const double value : {normal.x, normal.y, normal.z})
                normals.push_back(float(value));
        }
        const auto number = faces.empty() ? 1 : faces.back() + 1;
        for (std::uint32_t i = 2; i < corners.size(); ++i) {
            triangles.insert(triangles.end(), {start, start + i - 1, start + i});
            faces.push_back(number);
        }
    }
    void ring(const std::vector<Vec3> &corners) {
        for (std::size_t i = 0; i < corners.size(); ++i)
            edges.push_back({corners[i], corners[(i + 1) % corners.size()]});
    }

    /** The bar whose two ends have these corners; its long edges are drawn when it is not round. */
    void bar(const std::vector<Vec3> &from, const std::vector<Vec3> &to, bool round) {
        face({from.rbegin(), from.rend()});
        face(to);
        ring(from);
        ring(to);
        for (std::size_t i = 0; i < from.size(); ++i) {
            const auto next = (i + 1) % from.size();
            face({from[i], from[next], to[next], to[i]});
            if (!round)
                edges.push_back({from[i], to[i]});
        }
    }

    std::shared_ptr<const render::Body> body() const {
        if (triangles.empty())
            return nullptr;
        const std::uint32_t none = 0;
        const hc_mesh mesh{.point_count = points.size() / 3,
                           .positions = points.data(),
                           .normals = normals.data(),
                           .triangle_count = triangles.size() / 3,
                           .triangles = triangles.data(),
                           .triangle_faces = faces.data(),
                           .line_count = 0,
                           .line_starts = &none,
                           .line_edges = nullptr,
                           .line_positions = nullptr};
        return std::make_shared<const render::Body>(mesh);
    }
};

std::vector<Vec3> endOf(const QJsonValue &piece, const Vec3 &middle) {
    const auto u = vectorIn(piece["u"_L1]) * (piece["wide"_L1].toDouble() / 2), v = vectorIn(piece["v"_L1]) * (piece["high"_L1].toDouble() / 2);
    if (!piece["round"_L1].toBool())
        return {middle - u - v, middle + u - v, middle + u + v, middle - u + v};
    std::vector<Vec3> points;
    for (int i = 0; i < SIDES; ++i) {
        const double angle = 2 * std::numbers::pi * i / SIDES;
        points.push_back(middle + u * std::cos(angle) + v * std::sin(angle));
    }
    return points;
}

} // namespace

render::Vec3 vectorIn(const QJsonValue &value) { return {value[0].toDouble(), value[1].toDouble(), value[2].toDouble()}; }

QJsonObject boardPiece(const Vec3 &low, const Vec3 &high) {
    const double x = (low.x + high.x) / 2, y = (low.y + high.y) / 2;
    return {{u"adds"_s, true},
            {u"from"_s, QJsonArray{x, y, low.z}},
            {u"to"_s, QJsonArray{x, y, high.z}},
            {u"u"_s, QJsonArray{1, 0, 0}},
            {u"v"_s, QJsonArray{0, 1, 0}},
            {u"wide"_s, high.x - low.x},
            {u"high"_s, high.y - low.y}};
}

JointGhost jointGhost(const QJsonArray &pieces) {
    Shapes added, removed;
    for (const auto &piece : pieces) {
        auto &shapes = piece["adds"_L1].toBool() ? added : removed;
        shapes.bar(endOf(piece, vectorIn(piece["from"_L1])), endOf(piece, vectorIn(piece["to"_L1])), piece["round"_L1].toBool());
    }
    JointGhost ghost{.added = added.body(), .removed = removed.body(), .addedEdges = nullptr, .removedEdges = nullptr, .at = {}};
    if (!pieces.isEmpty())
        ghost.at = (vectorIn(pieces[0]["from"_L1]) + vectorIn(pieces[0]["to"_L1])) * 0.5;
    if (!added.edges.empty()) {
        render::Drawing whole(render::Plane{});
        for (const auto &edge : added.edges)
            whole.line_in_space(edge);
        ghost.addedEdges = whole.body();
    }
    if (!removed.edges.empty())
        ghost.removedEdges = render::dashes(removed.edges, 2.4, 1.6);
    return ghost;
}

JointGhost surfaceGhost(const std::vector<render::Vec3> &corners) {
    Shapes shapes;
    for (std::size_t i = 0; i + 2 < corners.size(); i += 3)
        shapes.face({corners[i], corners[i + 1], corners[i + 2]});
    return {.added = shapes.body(), .removed = nullptr, .addedEdges = nullptr, .removedEdges = nullptr, .at = {}};
}

JointGhost boardGhost(const QJsonArray &boards) {
    QJsonArray pieces;
    for (const auto &board : boards) {
        const auto low = vectorIn(board["low"_L1]), high = vectorIn(board["high"_L1]);
        pieces.append(boardPiece(low, high));
    }
    return jointGhost(pieces);
}

void addGhost(render::View &view, const JointGhost &ghost, const QColor &tint) {
    const auto colour = [&](float alpha) { return render::Colour{tint.redF(), tint.greenF(), tint.blueF(), alpha}; };
    for (const auto &[faces, edges, alpha] : {std::tuple{ghost.removed, ghost.removedEdges, 0.18F}, std::tuple{ghost.added, ghost.addedEdges, 0.4F}}) {
        if (faces)
            view.layers.push_back({.body = faces, .fill = colour(alpha), .line = {}, .width = 1, .over = true, .through = true});
        if (edges)
            view.layers.push_back({.body = edges, .fill = {}, .line = colour(1), .width = 1.5, .over = true});
    }
}

std::vector<render::Vec3> closedLine(const QJsonValue &corners) {
    std::vector<render::Vec3> points;
    for (const auto &one : corners.toArray())
        points.push_back(vectorIn(one));
    if (!points.empty())
        points.push_back(points.front());
    return points;
}

void addLines(render::View &view, const render::Drawing &lines, const QColor &colour, float width) {
    if (const auto body = lines.body())
        view.layers.push_back({.body = body, .fill = {}, .line = {colour.redF(), colour.greenF(), colour.blueF(), 1}, .width = width, .over = true});
}
