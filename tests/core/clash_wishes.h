// Rules at random that somebody may ask for in sketches of 200 shapes that are nearly fully defined (R-SKT-023, #177).
// The same everywhere: the numbers come from a generator of whole numbers and not from the distributions of the standard
// library, whose results differ from one library to the next. With them, how the card of a clash is judged: its time
// (R-SKT-023.C8) and its ways out (R-SKT-024.C8), #191.
#pragma once

#include "core/sketch/clash.h"
#include "core/sketch/fits.h"
#include "core/sketch/sketch.h"
#include "core/sketch/solver.h"

#include "sketch_fixtures.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <numbers>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace wishes {

using namespace fixtures;

/** SplitMix64. */
class Dice {
  public:
    explicit Dice(std::uint64_t seed) : state_(seed) {}
    std::uint64_t next() {
        auto z = state_ += 0x9e3779b97f4a7c15ull;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
        return z ^ (z >> 31);
    }
    /** A whole number below `end`. */
    std::size_t below(std::size_t end) { return static_cast<std::size_t>(next() % end); }

  private:
    std::uint64_t state_;
};

/** The name of an entity, such as `line-7`. */
inline std::string called(const char *kind, int number) { return std::string(kind) + "-" + std::to_string(number); }

/** 50 rectangles of four lines in five rows, each placed by the one beside it or below it; every fourth has no width. */
inline Sketch plates() {
    Sketch s;
    for (int k = 0; k < 50; ++k) {
        const double x = 40.0 * (k % 10), y = 30.0 * (k / 10);
        const auto side = [&](int i) { return called("line", 4 * k + i); };
        s.entities.insert(s.entities.end(), {line(side(1), x, y, x + 30, y), line(side(2), x + 30, y, x + 30, y + 20),
                                             line(side(3), x + 30, y + 20, x, y + 20), line(side(4), x, y + 20, x, y)});
        for (int i = 1; i <= 4; ++i) {
            rule(s, "coincident", {end(side(i)), start(side(i % 4 + 1))});
            rule(s, i % 2 ? "horizontal" : "vertical", {whole(side(i))});
        }
        if (k % 4)
            rule(s, "length", {whole(side(1))}, 30);
        rule(s, "length", {whole(side(2))}, 20);
        if (k == 0) {
            hold(s, start(side(1)));
        } else {
            const auto from = start(called("line", 4 * (k % 10 ? k - 1 : k - 10) + 1));
            rule(s, "horizontal_distance", {from, start(side(1))}, k % 10 ? 40 : 0);
            rule(s, "vertical_distance", {from, start(side(1))}, k % 10 ? 0 : 30);
        }
    }
    return s;
}

/** 100 circles with a point at each centre, all as large as the first, and the points in chains of sizes from the middle one. */
inline Sketch holes() {
    Sketch s;
    for (int k = 0; k < 100; ++k) {
        const double x = 10.0 * (k % 10), y = 10.0 * (k / 10);
        const auto centre = called("point", 2 * k + 1), round = called("circle", 2 * k + 2);
        s.entities.insert(s.entities.end(), {point(centre, x, y), circle(round, x, y, 3)});
        rule(s, "coincident", {whole(centre), center(round)});
        if (k == 0) {
            rule(s, "radius", {whole(round)}, 3);
            hold(s, whole(centre));
            continue;
        }
        rule(s, "equal", {whole(called("circle", k % 10 ? 2 * k : 2 * k - 18)), whole(round)});
        const auto before = whole(called("point", k % 10 ? 2 * k - 1 : 2 * k - 19));
        rule(s, k % 10 ? "horizontal" : "vertical", {before, whole(centre)});
        if (k % 13)
            rule(s, k % 10 ? "horizontal_distance" : "vertical_distance", {before, whole(centre)}, 10);
    }
    return s;
}

/** A frame of 200 lines in 50 squares that share no line: corners joined, sides equal, parallel and upright through each other. */
inline Sketch frame() {
    Sketch s;
    for (int k = 0; k < 50; ++k) {
        const double x = 20.0 * k;
        const auto side = [&](int i) { return called("line", 4 * k + i); };
        s.entities.insert(s.entities.end(), {line(side(1), x, 0, x + 20, 0), line(side(2), x + 20, 0, x + 20, 20), line(side(3), x + 20, 20, x, 20),
                                             line(side(4), x, 20, x + 20, 0)});
        for (int i = 1; i <= 3; ++i)
            rule(s, "coincident", {end(side(i)), start(side(i + 1))});
        rule(s, "coincident", {end(side(4)), end(side(1))});
        rule(s, "perpendicular", {whole(side(1)), whole(side(2))});
        rule(s, "parallel", {whole(side(1)), whole(side(3))});
        rule(s, "equal", {whole(side(1)), whole(side(3))});
        if (k == 0) {
            rule(s, "horizontal", {whole(side(1))});
            rule(s, "length", {whole(side(1))}, 20);
            rule(s, "length", {whole(side(2))}, 20);
            hold(s, start(side(1)));
            continue;
        }
        const auto last = [&](int i) { return called("line", 4 * k - 4 + i); };
        rule(s, "coincident", {end(last(1)), start(side(1))});
        rule(s, "collinear", {whole(last(1)), whole(side(1))});
        rule(s, "equal", {whole(last(2)), whole(side(2))});
        if (k % 8)
            rule(s, "equal", {whole(last(1)), whole(side(1))});
    }
    return s;
}

/** The eleven sketches: 200 entities each. */
inline constexpr int SKETCHES = 11;
inline Sketch sketch(int k) {
    constexpr std::array sliding{0, 1, 4, 8, 12, 16, 19};
    if (k < 7)
        return chain(20, sliding[static_cast<std::size_t>(k)]);
    return k == 7 ? random_fixture(19) : k == 8 ? plates() : k == 9 ? holes() : frame();
}

/** An item of a sketch at random: near another entity every second time when there is one, and a point of a line half of the time. */
inline Ref item(const Sketch &s, Dice &dice, std::size_t near_to) {
    const auto count = s.entities.size();
    const auto at = near_to < count && dice.below(2) ? std::min(count - 1, near_to + dice.below(16) - std::min<std::size_t>(near_to, 8)) : dice.below(count);
    const auto &one = s.entities[at];
    const auto place = dice.below(4);
    if (one.kind != Kind::line)
        return whole(one.id);
    return place == 0 ? start(one.id) : place == 1 ? end(one.id) : whole(one.id);
}

/** A wish that the rules of the sketch allow to ask for, which may be fulfilled, true already, or clash. */
inline sketch::Wish wish(const Sketch &s, Dice &dice) {
    constexpr std::array<std::string_view, 5> sizes{"length", "distance", "horizontal_distance", "vertical_distance", "angle"};
    const auto place = [&](const Ref &ref) {
        return static_cast<std::size_t>(std::find_if(s.entities.begin(), s.entities.end(), [&](const Entity &one) { return one.id == ref.entity; }) - s.entities.begin());
    };
    while (true) {
        const auto sort = dice.below(10);
        if (sort < 2) { // a size that is there changes
            std::vector<const Constraint *> all;
            for (const auto &one : s.constraints)
                if (one.value && *one.value > 0)
                    all.push_back(&one);
            const auto &one = *all[dice.below(all.size())];
            return {.type = {}, .items = {}, .value = static_cast<double>(1 + dice.below(60)), .rule = one.id};
        }
        std::vector<Ref> items{item(s, dice, s.entities.size())};
        const auto more = dice.below(8);
        for (std::size_t i = 0; i < (more < 2 ? 0u : more < 7 ? 1u : 2u); ++i)
            items.push_back(item(s, dice, place(items[0])));
        if (sort < 6) { // a new size
            const std::string type(sizes[dice.below(sizes.size())]);
            const double size = type == "angle" ? static_cast<double>(1 + dice.below(17)) * std::numbers::pi / 18 : static_cast<double>(1 + dice.below(200));
            if (type == "distance" && items.size() == 1)
                continue; // from the origin (R-SKT-056): newer than these wishes, whose numbers the tests name
            if (!sketch::problem(s, Constraint{"new", type, items, size, {}, true}))
                return {.type = type, .items = items, .value = size};
            continue;
        }
        auto fitting = sketch::fits(s, items).fitting;
        std::erase(fitting, "construction");
        std::erase(fitting, "lock");
        if (items.size() == 1)
            std::erase(fitting, "distance"); // as above
        std::sort(fitting.begin(), fitting.end()); // how near the geometry is to a rule may be rounded differently elsewhere
        if (!fitting.empty())
            return {.type = fitting[dice.below(fitting.size())], .items = items};
    }
}

/** The wishes for one sketch, or the first `count` of them. */
inline constexpr int EACH = 40;
inline std::vector<sketch::Wish> all(const Sketch &s, int k, int count = EACH) {
    Dice dice(177 + static_cast<std::uint64_t>(k));
    std::vector<sketch::Wish> out;
    for (int i = 0; i < count; ++i)
        out.push_back(wish(s, dice));
    return out;
}

/** Such as `length 45 line-3`. */
inline std::string text(const sketch::Wish &one) {
    auto out = one.rule.empty() ? one.type : one.rule;
    if (one.value)
        out += " " + std::to_string(*one.value);
    for (const auto &ref : one.items)
        out += " " + ref.entity + (ref.spot == Spot::start ? ".start" : ref.spot == Spot::end ? ".end" : "");
    return out;
}

/** Whether the long checks are asked for, with HACKCAD_LONG_TESTS=1 in the environment: all 440 wishes take about 150 s in a release build. */
inline bool long_tests() {
#if defined(_WIN32)
    char *value = nullptr;
    std::size_t size = 0;
    const bool on = _dupenv_s(&value, &size, "HACKCAD_LONG_TESTS") == 0 && value != nullptr && std::string_view(value) == "1";
    std::free(value);
    return on;
#else
    const char *value = std::getenv("HACKCAD_LONG_TESTS");
    return value != nullptr && std::string_view(value) == "1";
#endif
}

/** A size as the card writes it, such as `30 mm`. */
inline std::string millimetres(double size) {
    std::array<char, 40> out{};
    std::snprintf(out.data(), out.size(), "%g mm", size);
    return out.data();
}

/** Such as `10/14`: the sketch and the number of its wish. */
inline std::string named(int k, int i) { return std::to_string(k) + "/" + std::to_string(i); }

/** What the window asks first (R-SKT-023.C8): the card with its sentence, its rules and only the first way out; and how long it took. */
struct Card {
    std::variant<sketch::Ruled, sketch::Clash> made;
    double ms;
};
inline Card card(const Sketch &s, sketch::Wish wish) {
    wish.looking.most = 1;
    const auto from = std::chrono::steady_clock::now();
    auto made = sketch::add_rule(s, wish, millimetres);
    return {std::move(made), std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - from).count()};
}

// R-SKT-023.C8: the card of each clash within 3 s, and within 0.2 s on average.
inline constexpr double CARD_MOST_MS = 3000;
inline constexpr double CARD_MEAN_MS = 200;

/** A clash that is known to be slow: its sketch, its wish and how long its card took when it was put on the list. */
struct Known {
    int sketch;
    int wish;
    double ms;
};

/**
 * The cards that took longer than 0.5 s when #191 timed all 440 wishes (release build, Apple M-series, one after the other),
 * slowest first: the eight that #177 counted. Each spends its time before the first way is looked for, on the whole solve and
 * QuickXplain, which cannot be stopped yet; 10/14 (a frame of 544 rules) is the one over 3 s, the part of R-SKT-023.C8 that is
 * not met. The ninth slowest took 452 ms (0/26).
 */
inline constexpr std::array<Known, 8> SLOW{{{10, 14, 4878}, {3, 24, 1471}, {2, 33, 933}, {10, 0, 811}, {2, 9, 782}, {0, 7, 673}, {1, 32, 569}, {3, 22, 547}}};

/**
 * A card that is not on the list and takes longer than this is a new slow one: twice the 0.5 s from which #177 counted a card as
 * slow, so that a busy moment does not make one of the cards that took up to 452 ms new (a slower computer is allowed for by
 * timing::slower()). Lower than the 3 s of C8, so that a clash that becomes slow is seen before it reaches the limit.
 */
inline constexpr double NEW_SLOW_MS = 1000;

/**
 * The times of the cards of the clashes, judged against R-SKT-023.C8 and the list of the known slow ones. Each limit holds on the
 * computer where it was measured (timing::CALIBRATION_MS) and is multiplied by `slower`, how many times slower this one runs
 * (timing::slower()), so that a slower machine is held to the same measure.
 */
class Times {
  public:
    void add(int k, int i, double ms) { all_.push_back({k, i, ms}); }
    /** The mean over every card, the known slow ones too, as F-SKT-5 AC5 counts it. */
    double mean() const {
        double sum = 0;
        for (const auto &one : all_)
            sum += one.ms;
        return all_.empty() ? 0.0 : sum / static_cast<double>(all_.size());
    }
    double slowest() const {
        double out = 0;
        for (const auto &one : all_)
            out = std::max(out, one.ms);
        return out;
    }
    std::size_t count() const { return all_.size(); }

    /** What was found, with the limits multiplied by `slower`: the lines to print, and what fails. */
    struct Verdict {
        std::vector<std::string> known, failed;
    };
    Verdict judged(double slower) const {
        Verdict out;
        std::array<char, 200> line{};
        if (mean() >= CARD_MEAN_MS * slower) {
            std::snprintf(line.data(), line.size(), "the mean of the %zu cards is %.0f ms, not under %.0f ms", all_.size(), mean(),
                          CARD_MEAN_MS * slower);
            out.failed.emplace_back(line.data());
        }
        for (const auto &one : all_) {
            const auto known = std::find_if(SLOW.begin(), SLOW.end(), [&](const Known &slow) { return slow.sketch == one.k && slow.wish == one.i; });
            if (known == SLOW.end()) {
                if (one.ms > NEW_SLOW_MS * slower) {
                    std::snprintf(line.data(), line.size(), "%s: %.0f ms, a new slow card: not on the list of the known slow ones (wishes::SLOW), "
                                  "and over %.0f ms", named(one.k, one.i).c_str(), one.ms, NEW_SLOW_MS * slower);
                    out.failed.emplace_back(line.data());
                }
                continue;
            }
            // A known slow card is held to the 3 s of C8, unless it was over them already when it was put on the list (10/14).
            const bool over = one.ms > CARD_MOST_MS * slower;
            std::snprintf(line.data(), line.size(), "%s: %.0f ms (%.0f ms at #191)%s", named(one.k, one.i).c_str(), one.ms, known->ms,
                          over ? ", over the 3 s of R-SKT-023.C8" : one.ms < 500 * slower ? ", no longer slow: it may leave the list" : "");
            out.known.emplace_back(line.data());
            if (over && known->ms <= CARD_MOST_MS) {
                std::snprintf(line.data(), line.size(), "%s: %.0f ms, a known slow card over %.0f ms", named(one.k, one.i).c_str(), one.ms,
                              CARD_MOST_MS * slower);
                out.failed.emplace_back(line.data());
            }
        }
        return out;
    }

  private:
    struct One {
        int k, i;
        double ms;
    };
    std::vector<One> all_;
};

/**
 * The clashes, sketch and wish, that name the rules they fight with but offer no way out, against R-SKT-024.C8 ("at least one way
 * for each clash that it explains"): none since #220 (3/24 had none at #191). A clash that names no rule (9/23 and 10/16) explains
 * nothing and needs none.
 */
inline constexpr std::array<std::array<int, 2>, 0> NO_WAY{};

inline bool no_way_known(int k, int i) {
    return std::find(NO_WAY.begin(), NO_WAY.end(), std::array{k, i}) != NO_WAY.end();
}

/**
 * The driving rule of `now` that misses most, with its miss; empty when every rule holds within 1e-6. The eleven sketches are drawn
 * but not solved, and add_rule() solves only the part that hangs on the new rule: a rule that misses by just as much as it did in
 * `before` lies in a part that was not touched, and is left out.
 */
inline std::string worst_rule(const Sketch &now, const Sketch &before) {
    std::string out;
    double worst = 1e-6;
    for (const auto &c : now.constraints) {
        const double miss = c.driving ? fixtures::miss(now, c) : 0;
        if (!(miss >= worst)) // NaN: not measured here
            continue;
        const auto was = std::find_if(before.constraints.begin(), before.constraints.end(), [&](const Constraint &one) { return one.id == c.id; });
        if (was != before.constraints.end() && std::abs(fixtures::miss(before, *was) - miss) < 1e-9)
            continue;
        worst = miss;
        out = c.id + " (" + c.type + ") by " + std::to_string(miss);
    }
    return out;
}

/**
 * R-SKT-024.C8: what is wrong with the ways out of a clash, one line each; empty when there is at least one and each way, chosen
 * as Keep new chooses it, leaves a sketch that solves with every driving rule met, and the sketch shown while it is hovered meets
 * them too.
 */
inline std::vector<std::string> unmet_ways(int k, int i, const Sketch &s, const sketch::Wish &wish, const sketch::Clash &clash) {
    std::vector<std::string> out;
    if (clash.ways.empty() && !clash.rules.empty() && !no_way_known(k, i))
        out.emplace_back("no way out of a clash with " + std::to_string(clash.rules.size()) + " rules: not on the list wishes::NO_WAY");
    for (const auto &way : clash.ways) {
        std::string name;
        for (const auto &id : way.rules)
            name += (name.empty() ? "" : "+") + id;
        if (const auto rule = worst_rule(way.sketch, s); !rule.empty())
            out.push_back(name + ": the sketch shown misses " + rule);
        auto chosen = wish;
        chosen.remove = way.rules;
        chosen.looking = {};
        const auto made = sketch::add_rule(s, chosen, millimetres);
        const auto *ruled = std::get_if<sketch::Ruled>(&made);
        if (!ruled) {
            out.push_back(name + ": still a clash, " + std::get<sketch::Clash>(made).why);
            continue;
        }
        if (const auto again = sketch::solve(ruled->sketch); again.status != sketch::Status::solved)
            out.push_back(name + ": does not solve, " + again.reason);
        if (const auto rule = worst_rule(ruled->sketch, s); !rule.empty())
            out.push_back(name + ": misses " + rule);
    }
    return out;
}

} // namespace wishes
