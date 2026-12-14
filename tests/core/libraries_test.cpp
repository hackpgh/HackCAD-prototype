// The pinned libraries are not only found: they link, load and give right answers.
#include <BRepGProp.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <GProp_GProps.hxx>
#include <Eigen/Dense>

#include <gtest/gtest.h>

TEST(libraries, open_cascade_measures_a_box) {
    GProp_GProps properties;
    BRepGProp::VolumeProperties(BRepPrimAPI_MakeBox(10.0, 20.0, 30.0).Shape(), properties);
    EXPECT_NEAR(properties.Mass(), 6000.0, 1e-6);
}

TEST(libraries, eigen_solves_two_equations) {
    Eigen::Matrix2d a;
    a << 2, 1, 1, 3;
    const Eigen::Vector2d x = a.colPivHouseholderQr().solve(Eigen::Vector2d(5, 10));
    EXPECT_NEAR(x[0], 1.0, 1e-12);
    EXPECT_NEAR(x[1], 3.0, 1e-12);
}
