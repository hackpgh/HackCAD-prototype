// Rules at random in sketches of 200 shapes that are nearly fully defined: how long the card takes and what it offers
// (R-SKT-023 TC-2 and TC-5, R-SKT-024 TC-1 and TC-6, UXR-SKETCH-003, #177, #191). Here the first four wishes of each sketch,
// and the two that took the longest before; all 440 in clash_wishes.all_440, which runs only with HACKCAD_LONG_TESTS=1 set,
// and in the program sketch_clash_wishes, which prints a line for each.
#include "core/sketch/clash.h"
#include "core/sketch/fits.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <ratio>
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

using wishes::millimetres;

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

/**
 * The first `count` wishes of each sketch: with `times` the card of each clash timed against R-SKT-023.C8 (judged in an optimised
 * build), with `ways` every way out chosen (R-SKT-024.C8).
 */
void judge(int count, bool times_too, bool ways) {
    wishes::Times times;
    // How much slower this computer runs than the one the limits were measured on, before the cards and after them.
    const double before = times_too && timing::SLOW_BUILD.empty() ? timing::slower() : 1.0;
    std::size_t clashes = 0, chosen = 0;
    for (int k = 0; k < wishes::SKETCHES; ++k) {
        const auto s = wishes::sketch(k);
        const auto all = wishes::all(s, k, count);
        for (int i = 0; i < count; ++i) {
            const auto &wish = all[static_cast<std::size_t>(i)];
            SCOPED_TRACE(wishes::named(k, i) + " " + wishes::text(wish));
            if (times_too) {
                const auto card = wishes::card(s, wish);
                if (!std::holds_alternative<sketch::Clash>(card.made))
                    continue;
                times.add(k, i, card.ms);
            }
            if (!ways) {
                ++clashes;
                continue;
            }
            const auto made = sketch::add_rule(s, wish, millimetres);
            const auto *clash = std::get_if<sketch::Clash>(&made);
            if (!clash) {
                EXPECT_FALSE(times_too) << "the card had a clash, the whole search none";
                continue;
            }
            ++clashes;
            chosen += clash->ways.size();
            if (wishes::no_way_known(k, i))
                std::printf("known without a way out %s: %zu ways now%s\n", wishes::named(k, i).c_str(), clash->ways.size(),
                            clash->ways.empty() ? ", R-SKT-024.C8 not met" : ", it may leave wishes::NO_WAY");
            for (const auto &why : wishes::unmet_ways(k, i, s, wish, *clash))
                ADD_FAILURE() << why;
        }
    }
    std::printf("%zu clashes", clashes);
    if (times_too)
        std::printf("; the card with its first way: mean %.0f ms, the slowest %.0f ms", times.mean(), times.slowest());
    if (ways)
        std::printf("; %zu ways out chosen", chosen);
    std::printf("\n");
    EXPECT_GT(clashes, 0u);
    if (!times_too)
        return;
    const double slower = timing::SLOW_BUILD.empty() ? std::max(before, timing::slower()) : 1.0;
    const auto verdict = times.judged(slower);
    for (const auto &one : verdict.known)
        std::printf("known slow %s\n", one.c_str());
    if (!timing::SLOW_BUILD.empty()) {
        std::printf("the times are not judged in a build %.*s\n", static_cast<int>(timing::SLOW_BUILD.size()), timing::SLOW_BUILD.data());
        return;
    }
    std::printf("this computer runs %.2f times as long as the one the limits were measured on (at least 1): a mean under %.0f ms, a new "
                "card under %.0f ms, a known one under %.0f ms\n",
                slower, wishes::CARD_MEAN_MS * slower, wishes::NEW_SLOW_MS * slower, wishes::CARD_MOST_MS * slower);
    if (timing::SIMULATOR) {
        std::printf("the times are not judged in the simulator\n");
        return;
    }
    for (const auto &one : verdict.failed)
        ADD_FAILURE() << one;
}

} // namespace

// R-SKT-023 TC-5: the card of each clash of the first four wishes of each sketch, with the frame and one of the known slow
// ones (10/0), within the time of C8; a slow card that is not on the list fails. On a computer slower than the one the limits were
// measured on, each limit is multiplied by timing::slower().
TEST(clash_wishes, cards_in_time) { judge(4, true, false); }

// R-SKT-024 TC-6: every way out of each clash of the first four wishes of each sketch leaves a sketch with every rule met.
TEST(clash_wishes, every_way_out_holds) { judge(4, false, true); }

// R-SKT-023 TC-5 and R-SKT-024 TC-6 for all 440 wishes, about two and a half minutes in a release build: only with HACKCAD_LONG_TESTS=1 set.
TEST(clash_wishes, all_440) {
    if (!wishes::long_tests())
        GTEST_SKIP() << "all 440 wishes take minutes: set HACKCAD_LONG_TESTS=1 to run them";
    judge(wishes::EACH, true, true);
}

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

// R-SKT-024 TC-6 (#220): a side of a triangle of sketch 3 made 2 mm long, shorter than the other two allow (3/24). Taking out either
// length lets the whole chain behind the triangle move far, further than the quick solver reaches: no way was offered. Both ways
// hold now, the newest rule first; the card has the first at once and says that there are more.
TEST(clash_wishes, a_side_too_short_has_a_way_out) {
    const auto s = wishes::sketch(3);
    auto wish = wishes::all(s, 3, 25)[24];
    ASSERT_EQ(wish.rule, "c-166");
    const auto all = tried(s, wish);
    ASSERT_TRUE(std::holds_alternative<sketch::Clash>(all.made));
    const auto &full = std::get<sketch::Clash>(all.made);
    EXPECT_EQ(full.rules, (std::vector<std::string>{"c-165", "c-167"}));
    ASSERT_EQ(full.ways.size(), 2u);
    EXPECT_EQ(full.ways[0].rules, std::vector<std::string>{"c-167"});
    EXPECT_EQ(full.ways[1].rules, std::vector<std::string>{"c-165"});
    EXPECT_FALSE(full.more);
    for (const auto &why : wishes::unmet_ways(3, 24, s, wish, full))
        ADD_FAILURE() << why;

    wish.looking.most = 1;
    const auto first = tried(s, wish);
    ASSERT_TRUE(std::holds_alternative<sketch::Clash>(first.made));
    const auto &card = std::get<sketch::Clash>(first.made);
    ASSERT_EQ(card.ways.size(), 1u);
    EXPECT_EQ(card.ways[0].rules, full.ways[0].rules);
    EXPECT_EQ(card.ways[0].text, full.ways[0].text);
    EXPECT_TRUE(card.more);
    std::printf("3/24: the card %.0f ms, all ways %.0f ms\n", first.ms, all.ms);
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
