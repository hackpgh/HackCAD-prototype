/**
 * @file
 * How the faces, edges and corners of a shape hang together, and what each looks like (A-NAME-1, R-HIST-005). Part of the
 * kernel adapter; no Open CASCADE here.
 */
#pragma once

#include "core/kernel/kernel.h"

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace kernel {

/** What sort of part of a shape. */
enum class Part { face, edge, corner };

/** What touches what. All numbers count from 1 as those of a mesh; the first entry of each list is number 1. */
struct Anatomy {
    struct Edge {
        std::uint32_t first = 0, second = 0; ///< Its faces; equal where a round face closes on itself, second 0 for an open edge.
        std::uint32_t from = 0, to = 0;      ///< Its corners; equal for a closed edge.
        bool tip = false;                    ///< It has no length, as at the top of a cone.
    };
    std::vector<std::vector<std::uint32_t>> faces;   ///< The edges of each face, in rising order.
    std::vector<Edge> edges;
    std::vector<std::vector<std::uint32_t>> corners; ///< The faces at each corner, in rising order.
};

/** Reads it off the shape. Nothing is measured, so it is cheap. */
Result<Anatomy> anatomy(const Shape &shape);

/** The form of the surface of a face or of the line of an edge. */
enum class Form { flat, cylinder, cone, sphere, torus, surface, line, circle, ellipse, curve, point };

/** The name of a form as files have it. */
std::string_view name(Form form);
/** The form with a name; nothing for an unknown one. */
std::optional<Form> form_named(std::string_view name);

/** What a part looks like and where it is. */
struct Looks {
    Form form = Form::point;
    Vec3 centre; ///< The centre of mass of a face or an edge, or the place of a corner.
    /**
     * Of length 1: the outward normal of a flat face, else the axis of a surface or the normal of a circle, or where a line
     * runs. Nothing where there is none.
     */
    std::optional<Vec3> direction;
    bool one_way = false; ///< Whether the opposite direction is another one; only for the normal of a flat face.
    double size = 0;      ///< mm² of a face, mm of an edge, 0 of a corner.
    friend bool operator==(const Looks &, const Looks &) = default;
};

/** Looks at some parts of one sort, in the given order. This measures, so ask only for what is needed. */
Result<std::vector<Looks>> looks(const Shape &shape, Part part, const std::vector<std::uint32_t> &numbers);

/** The diagonal of the box around a shape, in mm. */
Result<double> diagonal(const Shape &shape);

} // namespace kernel
