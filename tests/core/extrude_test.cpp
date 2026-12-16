// The extrude feature: a pure function of its inputs and settings (A-EVAL-1 K1).
#include "core/features/extrude.h"

#include <gtest/gtest.h>

using namespace kernel;

namespace {

Profile block(const Plane &plane) {
    const Outline outline{Line{{0, 0}, {80, 0}}, Line{{80, 0}, {80, 40}}, Line{{80, 40}, {0, 40}},
                          Line{{0, 40}, {0, 0}}};
    return {outline, {}, plane};
}

} // namespace

TEST(extrude_feature, goes_along_the_normal_of_its_plane) {
    const auto shape = features::evaluate({block({{0, 0, 5}, {1, 0, 0}, {0, 0, -2}})}, {10});
    ASSERT_TRUE(shape);
    const auto size = measure(shape->shape);
    ASSERT_TRUE(size);
    EXPECT_NEAR(size->volume, 32000, 0.001);
    EXPECT_NEAR(size->low.z, -5, 1e-6);
    EXPECT_NEAR(size->high.z, 5, 1e-6);
}

TEST(extrude_feature, the_same_inputs_give_the_same_solid) {
    const features::ExtrudeInputs inputs{block({})};
    const auto first = features::evaluate(inputs, {10}), other = features::evaluate(inputs, {20}),
               second = features::evaluate(inputs, {10});
    ASSERT_TRUE(first && other && second);
    EXPECT_EQ(measure(first->shape)->volume, measure(second->shape)->volume);
    EXPECT_NEAR(measure(other->shape)->volume, 64000, 0.001);
}

TEST(extrude_feature, passes_on_why_it_failed) {
    const auto flat = features::evaluate({block({})}, {0});
    ASSERT_FALSE(flat);
    EXPECT_EQ(flat.failure().error, Error::zero_distance);
}
