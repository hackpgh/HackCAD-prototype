// Rules at random in sketches of 200 shapes that are nearly fully defined: how long the card takes and what it offers
// (R-SKT-023 TC-2, R-SKT-024 TC-1, UXR-SKETCH-003, #177). The full set of 440 wishes runs with sketch_clash_wishes, which
// is built with the tests but not run by ctest; here run the first four of each sketch but the frame, and the two that took
// the longest before.
#include "core/sketch/clash.h"
#include "core/sketch/fits.h"
#include "core/sketch/solver.h"

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "clash_wishes.h"
#include "sketch_fixtures.h"
#include "timing.h"

namespace {

using namespace fixtures;

std::string millimetres(double size) {
    std::array<char, 40> text{};
    std::snprintf(text.data(), text.size(), "%g mm", size);
    return text.data();
}

struct Tried {
    std::variant<sketch::Ruled, sketch::Clash> made;
    sketch::Effort effort;
    double ms;
};

Tried tried(const Sketch &s, const sketch::Wish &wish) {
    sketch::effort() = {};
    const auto from = std::chrono::steady_clock::now();
    auto made = sketch::add_rule(s, wish, millimetres);
    const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count();
    return {std::move(made), sketch::effort(), ms};
}

std::size_t ways_of(const Tried &one) {
    const auto *clash = std::get_if<sketch::Clash>(&one.made);
    return clash ? clash->ways.size() : 0;
}

} // namespace

// The wishes come from a generator of whole numbers whose results are the same on every system.
TEST(clash_wishes, dice_are_the_same_everywhere) {
    wishes::Dice dice(177);
    EXPECT_EQ(dice.next(), 8346100818921284029ull);
    EXPECT_EQ(dice.next(), 16805993506335290059ull);
    EXPECT_EQ(dice.next(), 17630533454448701142ull);
    const auto s = wishes::sketch(0);
    EXPECT_EQ(wishes::all(s, 0, 3).size(), 3u);
}

// No clash offers fewer ways out than before #177, and none takes long: counted in solves, with a generous limit in ms.
TEST(clash_wishes, first_of_each_sketch) {
    // Ways out before #177 of the first four wishes of sketches 0 to 9; -1 where the wish fits.
    constexpr std::array<std::array<int, 4>, 10> before{{{5, 2, 5, 4},
                                                          {-1, -1, 12, 2},
                                                          {4, -1, -1, -1},
                                                          {3, -1, 1, 6},
                                                          {5, 1, -1, 5},
                                                          {-1, -1, -1, -1},
                                                          {-1, -1, 3, 4},
                                                          {12, 3, -1, 3},
                                                          {9, -1, 1, 1},
                                                          {-1, -1, 12, 6}}};
    std::size_t solves = 0;
    double ms = 0;
    for (int k = 0; k < 10; ++k) {
        const auto s = wishes::sketch(k);
        const auto all = wishes::all(s, k, 4);
        for (std::size_t i = 0; i < 4; ++i) {
            SCOPED_TRACE(std::to_string(k) + "/" + std::to_string(i) + " " + wishes::text(all[i]));
            const auto one = tried(s, all[i]);
            const int was = before[static_cast<std::size_t>(k)][i];
            EXPECT_EQ(std::holds_alternative<sketch::Clash>(one.made), was >= 0);
            if (was >= 0) {
                EXPECT_GE(static_cast<int>(ways_of(one)), was);
            }
            EXPECT_LE(one.effort.solves, 1000u); // at most 329
            solves += one.effort.solves;
            ms += one.ms;
            if (timing::SLOW_BUILD.empty()) {
                EXPECT_LT(one.ms, 3000);
            }
        }
    }
    std::printf("40 wishes: %.0f ms, %zu solves\n", ms, solves);
    EXPECT_LE(solves, 4000u); // 1875
}

// The wish that took the longest before, 18,479 solves and 21 s, and one that was refused although it fits.
TEST(clash_wishes, slowest_before) {
    {
        const auto s = wishes::sketch(3);
        const auto one = tried(s, wishes::all(s, 3, 14)[13]);
        std::printf("3/13: %.0f ms, %zu solves, the largest thorough one of %zu entities\n", one.ms, one.effort.solves, one.effort.largest);
        ASSERT_TRUE(std::holds_alternative<sketch::Clash>(one.made));
        EXPECT_EQ(std::get<sketch::Clash>(one.made).rules.size(), 29u);
        EXPECT_GE(ways_of(one), 7u);
        EXPECT_LE(one.effort.solves, 1500u); // 401
        if (timing::SLOW_BUILD.empty()) {
            EXPECT_LT(one.ms, 5000);
        }
    }
    const auto s = wishes::sketch(2);
    const auto one = tried(s, wishes::all(s, 2, 23)[22]);
    EXPECT_TRUE(std::holds_alternative<sketch::Ruled>(one.made));
    EXPECT_LE(one.effort.solves, 100u); // 8, and 3,668 before
}

// The same clash gives the same card, and without ways out it says the same.
TEST(clash_wishes, same_card_twice_and_without_ways) {
    const auto s = wishes::sketch(1);
    auto wish = wishes::all(s, 1, 3)[2];
    const auto first = tried(s, wish), second = tried(s, wish);
    ASSERT_TRUE(std::holds_alternative<sketch::Clash>(first.made));
    const auto &a = std::get<sketch::Clash>(first.made);
    const auto &b = std::get<sketch::Clash>(second.made);
    EXPECT_EQ(a.why, b.why);
    EXPECT_EQ(a.rules, b.rules);
    ASSERT_EQ(a.ways.size(), b.ways.size());
    for (std::size_t i = 0; i < a.ways.size(); ++i)
        EXPECT_EQ(a.ways[i].rules, b.ways[i].rules);

    wish.ways = false;
    const auto bare = tried(s, wish);
    ASSERT_TRUE(std::holds_alternative<sketch::Clash>(bare.made));
    const auto &c = std::get<sketch::Clash>(bare.made);
    EXPECT_EQ(c.why, a.why);
    EXPECT_EQ(c.rules, a.rules);
    EXPECT_TRUE(c.ways.empty());
    EXPECT_LT(bare.effort.solves, first.effort.solves);
}

// R-SKT-023 TC-7: the card comes at once with its first way out, and the others are looked for beside the window. The first is the first
// of all; a search that is told to stop ends at once; and searches on other threads find what one on this thread finds.
TEST(clash_wishes, first_way_at_once_the_others_beside) {
    const auto s = wishes::sketch(1);
    auto wish = wishes::all(s, 1, 3)[2];
    const auto all = tried(s, wish);
    ASSERT_TRUE(std::holds_alternative<sketch::Clash>(all.made));
    const auto &full = std::get<sketch::Clash>(all.made);
    ASSERT_GT(full.ways.size(), 2u);
    EXPECT_FALSE(full.more);

    wish.looking.most = 1;
    const auto first = tried(s, wish);
    ASSERT_TRUE(std::holds_alternative<sketch::Clash>(first.made));
    const auto &card = std::get<sketch::Clash>(first.made);
    EXPECT_EQ(card.why, full.why);
    EXPECT_EQ(card.rules, full.rules);
    ASSERT_EQ(card.ways.size(), 1u);
    EXPECT_EQ(card.ways[0].rules, full.ways[0].rules);
    EXPECT_EQ(card.ways[0].text, full.ways[0].text);
    EXPECT_TRUE(card.more);
    EXPECT_LT(first.effort.solves, all.effort.solves);

    // Told to stop after a few tries, it ends with fewer ways and says that there may be more.
    int asked = 0;
    wish.looking = {.most = 0, .stop = [&] { return ++asked > 3; }};
    const auto stopped = tried(s, wish);
    ASSERT_TRUE(std::holds_alternative<sketch::Clash>(stopped.made));
    EXPECT_LT(std::get<sketch::Clash>(stopped.made).ways.size(), full.ways.size());
    EXPECT_TRUE(std::get<sketch::Clash>(stopped.made).more);
    EXPECT_LT(stopped.effort.solves, all.effort.solves);

    // Two searches at once on other threads, each on its copy: nothing is shared that one of them changes (run under ThreadSanitizer too).
    wish.looking = {};
    std::array<std::vector<std::vector<std::string>>, 2> found;
    {
        std::array<std::thread, 2> threads;
        for (std::size_t t = 0; t < threads.size(); ++t)
            threads[t] = std::thread([&, t, copy = s] {
                const auto made = sketch::add_rule(copy, wish, millimetres);
                if (const auto *clash = std::get_if<sketch::Clash>(&made))
                    for (const auto &way : clash->ways)
                        found[t].push_back(way.rules);
            });
        for (auto &thread : threads)
            thread.join();
    }
    for (const auto &ways : found) {
        ASSERT_EQ(ways.size(), full.ways.size());
        for (std::size_t i = 0; i < ways.size(); ++i)
            EXPECT_EQ(ways[i], full.ways[i].rules);
    }
}

// The patient solver says which rules fight when there is no solution, and finds one from far away when there is.
TEST(clash_wishes, patient_solver) {
    Sketch s;
    s.entities = {line("line-1", 0, 0, 10, 1)};
    rule(s, "horizontal", {whole("line-1")});
    rule(s, "length", {whole("line-1")}, 30);
    const auto distant = sketch::solve_patiently(s);
    ASSERT_EQ(distant.status, sketch::Status::solved);
    EXPECT_NEAR(distant.sketch.entities[0].numbers[3], distant.sketch.entities[0].numbers[1], 1e-6);

    rule(s, "vertical", {whole("line-1")});
    const auto none = sketch::solve_patiently(s);
    EXPECT_EQ(none.status, sketch::Status::failed);
    EXPECT_FALSE(none.fighting.empty());
    for (const auto &id : none.fighting)
        EXPECT_TRUE(id == "c-1" || id == "c-2" || id == "c-3") << id;
}
