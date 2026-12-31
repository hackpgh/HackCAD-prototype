// The first use of the geometry kernel in a process, by many threads at once (A-KERN-1 K5, #419). What Open CASCADE makes on first
// use can be tried once per process, so each try is a process of its own, first_use_child.
//
// Measured on a Mac with 18 cores before the change, 8 threads: hiding lines crashed 23 of 300 processes, the shared plane was made
// more than once or crashed in 298 of 300, and round shapes got wrong outlines in 4 of 10. The numbers of tries below follow from
// that: without the change the crash can still stay out of 30 tries, about one time in eleven; the plane shows the same fault.
#include <algorithm>
#include <chrono>
#include <string>
#include <thread>

#include <gtest/gtest.h>

#include "process.h"

namespace {

/** Starts first_use_child this many times, and says how the ones that did not go well ended. */
std::string trouble(const std::string &what, int tries) {
    const auto threads = std::clamp(std::thread::hardware_concurrency(), 2u, 8u);
    std::string result;
    for (int i = 0; i < tries; ++i) {
        Process process(HACKCAD_FIRST_USE_CHILD, {what, std::to_string(threads)});
        const auto code = process.ended(std::chrono::minutes(1));
        if (!code || *code != 0)
            result += "try " + std::to_string(i) + (!code        ? " went on too long\n"
                                                    : *code == 3 ? " made the plane more than once\n"
                                                    : *code == 4 ? " got other lines than each shape alone\n"
                                                                 : " ended with " + std::to_string(*code) + "\n");
    }
    return result;
}

TEST(first_use, threads_that_hide_lines_together_do_not_crash) {
    if (!Process::supported())
        GTEST_SKIP() << "this system cannot start a program";
    EXPECT_EQ(trouble("lines", 30), "");
}

TEST(first_use, the_shared_plane_is_made_once) {
    if (!Process::supported())
        GTEST_SKIP() << "this system cannot start a program";
    EXPECT_EQ(trouble("plane", 5), "");
}

TEST(first_use, views_made_together_have_the_lines_of_views_made_alone) {
    if (!Process::supported())
        GTEST_SKIP() << "this system cannot start a program";
    EXPECT_EQ(trouble("outlines", 6), "");
}

} // namespace
