#include <gtest/gtest.h>

TEST(sample, always_right) { EXPECT_EQ(1 + 1, 2); }
TEST(sample, depends_on_expected) { EXPECT_EQ(1 + 1, EXPECTED); }
