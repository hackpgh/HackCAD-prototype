#include <gtest/gtest.h>

namespace core {
int tested();
}

TEST(reports, calls_one_function) { EXPECT_EQ(core::tested(), 1); }
