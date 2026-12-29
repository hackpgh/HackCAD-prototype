#include "box_shape.h"

#include "ghosts.h"
#include "print_meshes.h"

#include <QJsonArray>

#include <array>

BoxShape boxShape(const std::array<render::Vec3, 8> &corners, double dash, double gap) {
    QJsonArray triangles;
    for (const auto &side : {std::array{0, 2, 3, 1}, {4, 5, 7, 6}, {0, 1, 5, 4}, {2, 6, 7, 3}, {0, 4, 6, 2}, {1, 3, 7, 5}}) // from outside, counter-clockwise
        for (const int corner : {side[0], side[1], side[2], side[0], side[2], side[3]})
            for (const double number : {corners[corner].x, corners[corner].y, corners[corner].z})
                triangles.append(number);
    render::Lines edges;
    for (int from = 0; from < 8; ++from)
        for (const int step : {1, 2, 4})
            if (!(from & step))
                edges.push_back({corners[from], corners[from | step]});
    return {.sides = print_meshes::surfaceOf(triangles, {}, {}), .edges = render::dashes(edges, dash, gap)};
}
