#include "core/cutting/sources.h"

#include "core/sketch/curves.h"
#include "core/sketch/spline.h"

#include <cmath>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

namespace core::cutting {
namespace {

Point point_of(sketch::Vec v) { return {v.x, v.y}; }

/** A curve of a sketch as a piece: a line, an arc or a circle, an ellipse, or a cubic curve. */
Piece piece_of(const sketch::Curve &curve, const std::string &source) {
    const Point middle = point_of(curve.middle);
    if (curve.straight)
        return line(point_of(curve.at(curve.from)), point_of(curve.at(curve.to)), source);
    if (curve.cubic) { // from the powers of t to the control points of a Bézier curve
        const Point along = point_of(curve.along), square = point_of(curve.square), cube = point_of(curve.cube);
        const Point c1 = middle + along * (1.0 / 3), c2 = c1 * 2 - middle + square * (1.0 / 3);
        return cubic(middle, c1, c2, cube + c2 * 3 - c1 * 3 + middle, source);
    }
    // A round one has `across` a quarter of a turn counter-clockwise of `along`.
    const double major = sketch::length(curve.along), minor = sketch::length(curve.across);
    const double turned = std::atan2(curve.along.y, curve.along.x);
    if (std::abs(major - minor) <= 1e-9 * major)
        return arc(middle, major, turned + curve.from, curve.to - curve.from, source);
    return ellipse(middle, point_of(curve.along), minor / major, curve.from, curve.to - curve.from, source);
}

} // namespace

std::vector<Piece> sketch_pieces(const sketch::Sketch &sketch) {
    std::vector<Piece> out;
    for (const auto &entity : sketch.entities) {
        if (entity.kind == sketch::Kind::point || entity.construction || entity.reference)
            continue;
        for (const auto &curve : sketch::curves_of(sketch, entity))
            out.push_back(piece_of(curve, entity.id));
    }
    return out;
}

std::vector<Piece> face_pieces(const std::vector<kernel::FaceEdge> &edges, std::set<std::string> &engraved) {
    using Form = kernel::Shadow::Form;
    std::vector<Piece> out;
    for (const auto &edge : edges) {
        const auto &n = edge.shadow.numbers;
        const std::string source = "edge-" + std::to_string(edge.edge);
        if (edge.engraved)
            engraved.insert(source);
        switch (edge.shadow.form) {
        case Form::line:
            out.push_back(line({n[0], n[1]}, {n[2], n[3]}, source));
            break;
        case Form::circle:
            out.push_back(arc({n[0], n[1]}, n[2], 0, TURN, source));
            break;
        case Form::arc:
            out.push_back(arc({n[0], n[1]}, n[2], n[3], n[4] - n[3], source));
            break;
        case Form::ellipse: {
            const Point centre{n[0], n[1]}, focus = Point{n[2], n[3]} - centre;
            const double major = std::hypot(size(focus), n[4]);
            out.push_back(ellipse(centre, unit(focus) * major, n[4] / major, 0, TURN, source));
            break;
        }
        case Form::curve:
            for (std::size_t i = 2; i + 1 < n.size(); i += 2)
                out.push_back(line({n[i - 2], n[i - 1]}, {n[i], n[i + 1]}, source));
            break;
        case Form::point:
            break;
        }
    }
    return out;
}

} // namespace core::cutting
