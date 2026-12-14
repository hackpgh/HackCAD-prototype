#include <gtest/gtest.h>

#include <limits>
#include <memory>

// volatile: the compiler must neither see the mistakes nor remove them.
TEST(memory, no_mistake) {
    volatile int last = 3;
    const auto values = std::make_unique<int[]>(4);
    EXPECT_EQ(values[last], 0);
}

TEST(memory, reads_past_the_end) {
    volatile int behind = 4;
    const std::unique_ptr<volatile int[]> values(new int[4]{});
    const int value = values[behind];
    EXPECT_EQ(value, value);
}

TEST(memory, overflows_a_signed_integer) {
    volatile int largest = std::numeric_limits<int>::max();
    volatile int sum = largest + 1;
    EXPECT_EQ(sum, sum);
}
