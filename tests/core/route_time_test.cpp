// How long route assist takes on a large board, and how soon it stops (R-ELEC-012 TC-3).
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "route_work.h"
#include "timing.h"

namespace {

using board_work::list;
using route_work::Assisted;
using route_work::faults;
using route_work::route;

// 220 x 88 mm with two copper layers and 22 connections between 44 buttons.
struct Handheld : Assisted {
    Handheld() : Assisted(R"("width":220,"height":88,"copper":2)") {
        std::vector<std::string> pins;
        for (int row = 0; row < 4; ++row)
            for (int column = 0; column < 11; ++column) {
                part("tactile-button", -95 + 19 * column, -30 + 20 * row);
                pins.push_back("S" + std::to_string(row * 11 + column + 1) + ".1");
            }
        std::mt19937 random(7);
        for (std::size_t i = pins.size(); i > 1; --i)
            std::swap(pins[i - 1], pins[random() % i]);
        for (std::size_t i = 0; i < pins.size(); i += 2) {
            connect(pins[i], pins[i + 1]);
            nets.push_back(net_of(pins[i]));
        }
    }
    std::vector<std::string> nets;
};

TEST(route_time, one_net_of_a_large_board_within_a_second) { // R-ELEC-012 TC-3
    using Clock = std::chrono::steady_clock;
    Handheld work;
    ASSERT_EQ(work.nets.size(), 22U);
    std::size_t open = 0;
    double longest = 0;
    for (std::size_t i = 0; i + 1 < work.nets.size(); ++i) {
        const auto start = Clock::now();
        const auto found = work.suggest(work.nets[i]);
        longest = std::max(longest, std::chrono::duration<double>(Clock::now() - start).count());
        open += list(found, "open").size();
        ASSERT_EQ(work.apply(found, work.nets[i]), "ok");
    }
    EXPECT_EQ(open, 0U);
    EXPECT_EQ(faults(work.view("board"), 220, 88), std::vector<std::string>{});
    std::vector<double> runs;
    for (int run = 0; run < 10; ++run) {
        const auto start = Clock::now();
        EXPECT_EQ(route(work.model(), work.nets.back()).open.size(), 0U);
        runs.push_back(std::chrono::duration<double>(Clock::now() - start).count());
    }
    std::sort(runs.begin(), runs.end());
    std::printf("median %.3f s, longest of the 21 before %.3f s\n", runs[5], longest);
    if (timing::SLOW_BUILD.empty()) {
        EXPECT_LT(runs[5], 1.0 * timing::slower());
    }
}

TEST(route_time, stops_when_told) { // R-ELEC-012 TC-3
    using Clock = std::chrono::steady_clock;
    Handheld work;
    const auto before = json::write(work.view("board"));
    for (const int wait : {0, 5, 20}) {
        std::atomic<bool> stop{false};
        Clock::time_point told;
        std::thread other([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(wait));
            told = Clock::now();
            stop = true;
        });
        bool stopped = true;
        while (!stop || stopped) { // work until it is told to stop, and one round more
            const auto found = route(work.model(), work.nets.back(), [&] { return stop.load(); });
            stopped = !found.stopped;
            if (!stopped)
                EXPECT_TRUE(found.change.empty());
            if (stop && found.stopped)
                break;
        }
        const auto back = Clock::now();
        other.join();
        EXPECT_LT(std::chrono::duration<double>(back - told).count(), 0.1 * (timing::SLOW_BUILD.empty() ? timing::slower() : 20));
    }
    EXPECT_EQ(before, json::write(work.view("board")));
}

} // namespace
