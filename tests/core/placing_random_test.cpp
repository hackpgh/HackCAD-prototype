// The places and the free movements of constrained parts against equations that are worked out here from the sizes of the boxes and
// nothing else, for random parts and constraints; and how long it takes with many parts (R-ASM-011, R-ASM-012).
#include "core/assembly/assembly.h"

#include "placing_work.h"
#include "timing.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iostream>
#include <memory>
#include <numbers>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace {

using placing_work::Bench;
using placing_work::in_quotes;
using placing_work::shifted;
using placing_work::turned;

constexpr double RAD = std::numbers::pi / 180;

/** A box on the table, 0 to `wide` and 0 to `deep`, as far as a drawing on paper has it. */
struct Sheet {
    std::string id;
    double wide, deep;
    double x = 0, y = 0, turn = 0; // in radians
    std::array<double, 2> at(double u, double v) const { return {x + u * std::cos(turn) - v * std::sin(turn), y + u * std::sin(turn) + v * std::cos(turn)}; }
};
using Paper = std::vector<Sheet>;

/** What is picked on a box: its middle, or one of its sides with a point on it and its direction. */
struct Pick {
    std::size_t sheet;
    int side = 0; // 0 the whole, else that of `line-1` to `line-4`
    std::array<double, 2> point(const Paper &paper) const {
        const auto &one = paper[sheet];
        const std::array<std::array<double, 2>, 5> all{{{one.wide / 2, one.deep / 2}, {one.wide / 2, 0}, {one.wide, one.deep / 2}, {one.wide / 2, one.deep}, {0, one.deep / 2}}};
        return one.at(all.at(static_cast<std::size_t>(side))[0], all.at(static_cast<std::size_t>(side))[1]);
    }
    double way(const Paper &paper) const { return paper[sheet].turn + (side % 2 ? 0 : 90 * RAD); }
    std::string text(const Bench &bench, const Paper &paper) const {
        return side ? bench.side(paper[sheet].id, "line-" + std::to_string(side)) : Bench::whole(paper[sheet].id);
    }
};

/** What a constraint wants to be 0, by where the sheets are. */
using Wants = std::function<std::vector<double>(const Paper &)>;

double cross(const std::array<double, 2> &from, const std::array<double, 2> &to, double way) {
    return -(to[0] - from[0]) * std::sin(way) + (to[1] - from[1]) * std::cos(way);
}

Paper readPlaces(const Bench &bench, Paper paper) {
    for (auto &one : paper) {
        const auto at = bench.at(one.id);
        one.x = at.shift.x;
        one.y = at.shift.y;
        one.turn = std::atan2(at.turn[3], at.turn[0]);
    }
    return paper;
}

std::size_t rank_of(std::vector<std::vector<double>> rows, bool &sure) {
    std::size_t rank = 0;
    while (true) {
        double most = 0;
        std::size_t row = 0, column = 0;
        for (std::size_t i = rank; i < rows.size(); ++i)
            for (std::size_t j = 0; j < rows[i].size(); ++j)
                if (std::abs(rows[i][j]) > most)
                    most = std::abs(rows[i][j]), row = i, column = j;
        sure = sure && (most > 1e-2 || most < 1e-5);
        if (most < 1e-4)
            return rank;
        std::swap(rows[rank], rows[row]);
        for (std::size_t i = rank + 1; i < rows.size(); ++i) {
            const double times = rows[i][column] / rows[rank][column];
            for (std::size_t j = 0; j < rows[i].size(); ++j)
                rows[i][j] -= times * rows[rank][j];
        }
        ++rank;
    }
}

/**
 * In how many ways each sheet but the first can move under the constraints: those of all together less those with it held. Those that
 * `stands` names count as nailed down.
 */
std::vector<std::size_t> free_ways(const Paper &paper, const std::vector<Wants> &all, const std::vector<bool> &stands, bool &sure) {
    std::vector<std::vector<double>> rows;
    constexpr double STEP = 1e-4;
    for (const auto &wants : all) {
        std::vector<std::vector<double>> its(wants(paper).size());
        for (std::size_t i = 1; i < paper.size(); ++i)
            for (const auto what : {&Sheet::x, &Sheet::y, &Sheet::turn}) {
                const double step = what == &Sheet::turn ? STEP / 30 : STEP; // so that a turn weighs as much as a shift
                auto more = paper, less = paper;
                more[i].*what += step;
                less[i].*what -= step;
                const auto up = wants(more), down = wants(less);
                for (std::size_t k = 0; k < its.size(); ++k)
                    its[k].push_back(stands[i] ? 0 : (up[k] - down[k]) / (2 * STEP));
            }
        rows.insert(rows.end(), its.begin(), its.end());
    }
    const auto together = rank_of(rows, sure);
    std::vector<std::size_t> result;
    for (std::size_t i = 1; i < paper.size(); ++i) {
        auto without = rows;
        for (auto &row : without)
            row.erase(row.begin() + static_cast<std::ptrdiff_t>(3 * (i - 1)), row.begin() + static_cast<std::ptrdiff_t>(3 * i));
        result.push_back(3 - together + rank_of(without, sure));
    }
    return result;
}

struct Table {
    Bench bench;
    Paper paper;
    std::vector<Wants> wants;
    std::vector<std::size_t> group{0}; ///< Of each sheet: one that its constraints tie it to, the same for all that are tied together.
    std::mt19937 random;
    explicit Table(unsigned seed, int boxes) : random(seed) {
        paper.push_back({bench.place(bench.box("Case", 200, 100, 3)), 200, 100});
        for (int i = 0; i < boxes; ++i) {
            const double wide = 10 + i * 3, deep = 24 - i * 2;
            const auto part = bench.box("Block " + std::to_string(i), wide, deep, 8);
            paper.push_back({bench.place(part, turned(between(-170, 170), between(0, 200), between(0, 100), 3 + i)), wide, deep});
            group.push_back(group.size());
        }
        paper = readPlaces(bench, paper);
    }
    double between(double low, double high) { return std::uniform_real_distribution(low, high)(random); }
    int one_of(int low, int high) { return std::uniform_int_distribution(low, high)(random); }

    /** Tries a constraint; true when it was taken, and then everything holds. */
    bool hold(const std::string &kind, const std::vector<Pick> &picks, const std::string &more, const Wants &its) {
        std::vector<std::string> ends;
        for (const auto &pick : picks)
            ends.push_back(pick.text(bench, paper));
        const auto before = json::write(core::to_json(bench.model()));
        if (!bench.no(kind, ends, more).empty()) {
            EXPECT_EQ(json::write(core::to_json(bench.model())), before) << kind;
            return false;
        }
        wants.push_back(its);
        for (const auto &pick : picks) { // what is locked is held by the case
            const auto [low, high] = std::minmax({group[picks[0].sheet], kind == "lock" ? 0 : group[pick.sheet]});
            std::ranges::replace(group, std::size_t{high}, std::size_t{low});
        }
        paper = readPlaces(bench, paper);
        for (const auto &one : wants)
            for (const double off : one(paper))
                EXPECT_LT(std::abs(off), 1e-3) << kind << ' ' << more;
        return true;
    }
    /**
     * What the counts are taken against: of those that are tied to each other but not to the case, the one that the others are
     * positioned by. It says that it is free, and only one of them does.
     */
    std::vector<bool> stands() const {
        std::vector<bool> all(paper.size());
        for (std::size_t i = 1; i < paper.size(); ++i)
            all[i] = ways(i) == "free";
        for (std::size_t one = 0; one < paper.size(); ++one) {
            int said = 0;
            for (std::size_t i = 1; i < paper.size(); ++i)
                said += group[i] == one && all[i];
            EXPECT_EQ(said, one > 0 && std::ranges::count(group, one) > 0) << "of those tied to " << one;
        }
        return all;
    }
    std::string ways(std::size_t sheet) const { return bench.state(paper[sheet].id); }
};

std::size_t count(const std::string &state) { return state == "placed" ? 0 : state == "free" ? 3 : 1 + static_cast<std::size_t>(std::ranges::count(state.substr(8), ' ')); }

/** The equations of a random constraint between a box and another thing. */
struct Rule {
    std::string kind, more;
    std::vector<Pick> picks;
    Wants wants;
};

Rule rule(Table &table, const std::string &kind, std::size_t first, std::size_t other, std::size_t third) {
    const auto number = [](double value) { return std::to_string(value); };
    Rule it{.kind = kind, .more = {}, .picks = {{first}, {other}}, .wants = {}};
    const auto a = Pick{first};
    if (kind == "centre" || kind == "concentric") {
        const auto b = Pick{other};
        it.wants = [=](const Paper &paper) { return std::vector{a.point(paper)[0] - b.point(paper)[0], a.point(paper)[1] - b.point(paper)[1]}; };
    } else if (kind == "distance" && table.one_of(0, 1)) {
        const Pick b{other, table.one_of(1, 4)};
        const double value = table.between(5, 40);
        it.picks[1] = b;
        it.more = R"(,"value":)" + number(value);
        it.wants = [=](const Paper &paper) { return std::vector{std::abs(cross(b.point(paper), a.point(paper), b.way(paper))) - std::stod(number(value))}; };
    } else if (kind == "distance") {
        const Pick b{other};
        const double value = table.between(20, 60);
        it.more = R"(,"along":"straight","value":)" + number(value);
        it.wants = [=](const Paper &paper) {
            return std::vector{std::hypot(a.point(paper)[0] - b.point(paper)[0], a.point(paper)[1] - b.point(paper)[1]) - std::stod(number(value))};
        };
    } else if (kind == "align") { // in the directions that the plane had when it was made: those of the sub-assembly, turned with the target
        const Pick b{other};
        const bool level = table.one_of(0, 1);
        const double turn = table.paper[other].turn;
        it.more = level ? R"(,"along":"x")" : R"(,"along":"y")";
        it.wants = [=](const Paper &paper) { return std::vector{cross(b.point(paper), a.point(paper), paper[other].turn - turn + (level ? 0 : 90 * RAD))}; };
    } else if (kind == "angle") {
        const Pick mine{first, table.one_of(1, 4)}, b{other, table.one_of(1, 4)};
        const double value = table.between(-80, 80);
        it.picks = {mine, b};
        it.more = R"(,"value":)" + number(value);
        it.wants = [=](const Paper &paper) { return std::vector{30 * std::sin(mine.way(paper) - b.way(paper) - std::stod(number(value)) * RAD)}; };
    } else if (kind == "symmetric") {
        const Pick b{other}, line{third, table.one_of(1, 4)};
        it.picks = {a, b, line};
        it.wants = [=](const Paper &paper) {
            const auto p = a.point(paper), q = b.point(paper), on = line.point(paper);
            const double way = line.way(paper);
            return std::vector{cross(on, p, way) + cross(on, q, way), (p[0] - q[0]) * std::cos(way) + (p[1] - q[1]) * std::sin(way),
                               30 * std::sin(2 * (paper[first].turn + paper[other].turn - 2 * way)) / 2};
        };
    } else {
        const auto was = table.paper[first];
        it.picks = {a};
        it.wants = [=](const Paper &paper) { return std::vector{paper[first].x - was.x, paper[first].y - was.y, 30 * std::sin(paper[first].turn - was.turn)}; };
    }
    return it;
}

// R-ASM-011 TC-5
TEST(PlacingsAtRandom, TakeAwayAsManyMovementsAsTheyShould) {
    const std::vector<std::pair<std::string, std::size_t>> takes{{"centre", 2}, {"concentric", 2}, {"distance", 1}, {"align", 1}, {"symmetric", 3}, {"angle", 1}, {"lock", 3}};
    for (unsigned seed = 1; seed <= 12; ++seed)
        for (const auto &[kind, taken] : takes) {
            Table table(seed, 2);
            if (kind == "symmetric") // the other one of the pair is placed
                ASSERT_TRUE(table.hold("lock", {{2}}, "", rule(table, "lock", 2, 0, 0).wants));
            const auto one = rule(table, kind, 1, kind == "symmetric" ? 2 : 0, 0);
            const auto beside = table.paper[2];
            ASSERT_TRUE(table.hold(kind, one.picks, one.more, one.wants)) << kind << " with seed " << seed;
            EXPECT_EQ(count(table.ways(1)), 3 - taken) << kind << " with seed " << seed << ": " << table.ways(1);
            EXPECT_EQ(table.paper[2].x, beside.x) << "what has nothing to do with it stays";
        }
}

TEST(PlacingsAtRandom, HoldAndCountAsOnPaper) {
    constexpr std::array<const char *, 8> KINDS{"centre", "distance", "distance", "distance", "align", "angle", "symmetric", "lock"};
    int taken = 0, refused = 0, counted = 0;
    for (unsigned seed = 100; seed < 160; ++seed) {
        Table table(seed, 4);
        for (int n = 0; n < 7; ++n) {
            std::array<std::size_t, 5> order{0, 1, 2, 3, 4};
            std::ranges::shuffle(order, table.random);
            if (order[0] == 0)
                std::swap(order[0], order[1]);
            const auto one = rule(table, KINDS.at(static_cast<std::size_t>(table.one_of(0, 7))), order[0], order[1], order[2]);
            ++(table.hold(one.kind, one.picks, one.more, one.wants) ? taken : refused);
            bool sure = true;
            const auto ways = free_ways(table.paper, table.wants, table.stands(), sure);
            if (!sure)
                continue;
            for (std::size_t i = 1; i < table.paper.size(); ++i, ++counted)
                EXPECT_EQ(count(table.ways(i)), ways[i - 1]) << "seed " << seed << ", constraint " << n << ", block " << i << ": " << table.ways(i);
        }
        // Drawn anywhere, all still holds, and what is placed stays.
        const auto which = static_cast<std::size_t>(table.one_of(1, 4));
        const auto before = table.paper;
        const auto state = table.ways(which);
        table.bench.refused("move_instances", R"({"instances":[)" + in_quotes(table.paper[which].id) + R"(],"by":)" + shifted(17, -11, 0) + "}");
        table.paper = readPlaces(table.bench, table.paper);
        for (const auto &wants : table.wants)
            for (const double off : wants(table.paper))
                EXPECT_LT(std::abs(off), 1e-3) << "seed " << seed;
        if (state == "placed")
            EXPECT_NEAR(std::hypot(table.paper[which].x - before[which].x, table.paper[which].y - before[which].y), 0, 1e-3) << "seed " << seed;
        EXPECT_NEAR(table.paper[0].x, 0, 1e-9) << "the case never moves";
    }
    std::cout << taken << " constraints taken, " << refused << " refused, " << counted << " counts of free ways compared\n";
    EXPECT_GT(taken, 200);
    EXPECT_GT(refused, 20);
    EXPECT_GT(counted, 1000);
}

/** So many blocks in a chain, each level with the one before and turned as it. */
void chain(core::Model &model, const std::string &placing, int from, int to, const std::string &with) {
    const auto pattern = *assembly::find_placing(model, placing), angle = *assembly::find_placing(model, with);
    for (int i = from; i <= to; ++i)
        for (const auto &rule : {pattern, angle}) {
            auto one = rule;
            one.id = "placing-" + std::to_string(model.placings.size() + 1);
            one.ends[0].end.place = "inst-" + std::to_string(i);
            one.ends[1].end.place = "inst-" + std::to_string(i - 1);
            one.ends[1].end.frame = one.ends[0].end.frame;
            model.placings.push_back(std::make_shared<const assembly::Placing>(one));
        }
}

double dragged(core::Model &model, const std::string &which) {
    return timing::best_within(16, [&] { // each run moves it on from where the last one left it
        const auto begin = std::chrono::steady_clock::now();
        constexpr int STEPS = 20;
        for (int i = 0; i < STEPS; ++i)
            EXPECT_FALSE(assembly::move(model, {which}, assembly::motion_of({1, 0, 0, 0, 1, 0, 0, 0, 1, 0.5, 0.2, 0})));
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count() / STEPS;
    });
}

core::Model row_of(int parts, int constrained) {
    Bench bench;
    const auto box = bench.box("Block", 10, 10, 10);
    for (int i = 0; i < 3; ++i)
        bench.place(box, shifted(12 * i, 0, 0));
    const auto level = bench.hold("align", {Bench::whole("inst-3"), Bench::whole("inst-2")}, R"(,"along":"x")");
    const auto angle = bench.hold("angle", {bench.side("inst-3", "line-1"), bench.side("inst-2", "line-1")}, R"(,"value":0)");
    auto model = bench.model();
    for (int i = 4; i <= parts; ++i) {
        auto one = *model.instances.front();
        one.id = "inst-" + std::to_string(i);
        one.name = "Block " + std::to_string(i);
        one.at[9] = 12.0 * (i - 1);
        model.instances.push_back(std::make_shared<const assembly::Instance>(one));
    }
    chain(model, level, 4, constrained + 1, angle);
    chain(model, level, 2, 2, angle);
    return model;
}

// R-ASM-011 TC-6, through the model: 50 parts under 100 constraints.
TEST(PlacingsTiming, FiftyPartsUnderAHundredFollowThePointer) {
    auto model = row_of(51, 50);
    ASSERT_EQ(model.placings.size(), 100U);
    const double each = dragged(model, "inst-26");
    std::cout << "one step of dragging: " << each << " ms\n";
    EXPECT_LT(each, 16);
    EXPECT_NEAR(assembly::find(model, "inst-26")->at[10], 0, 1e-3);
}

// UXR-REND-001: the same in an assembly of 500 parts, of which 200 are positioned in rows of 20.
TEST(PlacingsTiming, FollowThePointerWithFiveHundredParts) {
    auto model = row_of(500, 200);
    std::erase_if(model.placings, [](const auto &one) { return one->ends[1].end.place.ends_with("0") || one->ends[1].end.place.ends_with("5"); });
    const double each = dragged(model, "inst-103");
    std::cout << "one step of dragging among 500: " << each << " ms\n";
    EXPECT_LT(each, 16);
}

} // namespace
