// Rules at random that somebody may ask for in sketches of 200 shapes that are nearly fully defined (R-SKT-023, #177).
// The same everywhere: the numbers come from a generator of whole numbers and not from the distributions of the standard
// library, whose results differ from one library to the next.
#pragma once

#include "core/sketch/fits.h"
#include "core/sketch/sketch.h"

#include "sketch_fixtures.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <string>
#include <string_view>
#include <utility>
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
            if (!sketch::problem(s, Constraint{"new", type, items, size, {}, true}))
                return {.type = type, .items = items, .value = size};
            continue;
        }
        auto fitting = sketch::fits(s, items).fitting;
        std::erase(fitting, "construction");
        std::erase(fitting, "lock");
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

} // namespace wishes
