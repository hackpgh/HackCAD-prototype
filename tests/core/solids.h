// Small helpers for the tests of revolve, sweep and loft: shapes, slices and outcomes.
#pragma once

#include "core/kernel/anatomy.h"
#include "core/kernel/history.h"
#include "core/kernel/kernel.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace solids {

using namespace kernel;

inline Outline rectangle(double x0, double y0, double x1, double y1) {
    return {Line{{x0, y0}, {x1, y0}}, Line{{x1, y0}, {x1, y1}}, Line{{x1, y1}, {x0, y1}}, Line{{x0, y1}, {x0, y0}}};
}

/** The name of the error, or "ok". */
template <typename T> std::string outcome(const Result<T> &result) { return result ? "ok" : name(result.failure().error); }

inline Measures measured(const Shape &shape) {
    const auto result = measure(shape);
    EXPECT_TRUE(result);
    return result ? *result : Measures{};
}

/** The area of the section of a shape at a height: the top of a thin slice of it, which is flat. */
inline double section_at(const Shape &shape, double z) {
    constexpr double THIN = 0.01;
    const auto slab = box(2000, 2000, THIN);
    const auto there = moved(*slab, {-1000, -1000, z - THIN});
    EXPECT_TRUE(there);
    const auto slice = combine(Boolean::intersect, shape, *there);
    if (!slice)
        return 0;
    const auto parts = anatomy(*slice);
    if (!parts)
        return 0;
    std::vector<std::uint32_t> all;
    for (std::size_t i = 1; i <= parts->faces.size(); ++i)
        all.push_back(static_cast<std::uint32_t>(i));
    const auto faces = looks(*slice, Part::face, all);
    double area = 0;
    if (faces)
        for (const Looks &face : *faces)
            if (face.form == Form::flat && face.direction && face.direction->z > 0.999 && std::abs(face.centre.z - z) < 1e-6)
                area += face.size;
    return area;
}

} // namespace solids
