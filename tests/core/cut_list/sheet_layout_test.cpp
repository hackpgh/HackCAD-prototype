// The layout of parts on sheets (R-WOOD-018).
#include "core/stock/sheet_layout.h"
#include "cut_list_work.h"

#include <chrono>
#include <cmath>
#include <random>
#include <string>
#include <vector>

using namespace cut_list_work;
using stock::Packed;
using stock::Panel;
using stock::Placed;

namespace {

constexpr double LONG = 96, WIDE = 48, KERF = 0.125, NEAR = 1e-6;

/** Whether saw cuts from side to side free every panel of a rectangle, with the kerf between any two. */
bool cut_free(const std::vector<Placed> &panels) {
    if (panels.size() < 2)
        return true;
    for (const bool along : {true, false}) {
        const auto low = [&](const Placed &one) { return along ? one.x : one.y; };
        const auto high = [&](const Placed &one) { return along ? one.x + one.along : one.y + one.across; };
        for (const auto &before : panels) {
            const double at = high(before);
            std::vector<Placed> here, there;
            for (const auto &one : panels)
                (low(one) >= at + KERF - NEAR ? there : here).push_back(one);
            if (there.empty() || std::ranges::any_of(here, [&](const Placed &one) { return high(one) > at + NEAR; }))
                continue;
            return cut_free(here) && cut_free(there);
        }
    }
    return false;
}

void expect_good(const Packed &packed, const std::vector<Panel> &panels) {
    std::vector<int> seen(panels.size());
    for (const auto &sheet : packed.sheets) {
        for (const auto &one : sheet.panels) {
            ++seen.at(one.panel);
            const auto &panel = panels[one.panel];
            EXPECT_NEAR(one.along, one.turned ? panel.width : panel.length, NEAR);
            EXPECT_NEAR(one.across, one.turned ? panel.length : panel.width, NEAR);
            EXPECT_TRUE(!one.turned || panel.may_turn);
            EXPECT_GE(std::min(one.x, one.y), 0);
            EXPECT_LE(one.x + one.along, LONG + NEAR);
            EXPECT_LE(one.y + one.across, WIDE + NEAR);
        }
        EXPECT_TRUE(cut_free(sheet.panels));
    }
    for (const auto index : packed.too_large)
        ++seen.at(index);
    for (const int times : seen)
        EXPECT_EQ(times, 1);
}

std::string all_of(const Packed &packed) {
    std::string text;
    for (const auto &sheet : packed.sheets) {
        for (const auto &one : sheet.panels)
            text += std::to_string(one.panel) + "@" + std::to_string(one.x) + "," + std::to_string(one.y) + (one.turned ? "t " : " ");
        for (const auto &cut : sheet.cuts)
            text += "|" + std::to_string(cut.x1) + "," + std::to_string(cut.y1) + "," + std::to_string(cut.x2) + "," + std::to_string(cut.y2);
        text += "\n";
    }
    return text;
}

const json::Value &first_stock(const json::Value &layout) { return layout.member("stocks")->as<json::Array>()->front(); }

} // namespace

// trace: R-WOOD-018.TC-1
TEST(sheet_layout, the_kerf_decides_whether_eight_squares_fit) {
    for (const auto &[side, sheets, used] : {std::tuple{"23.9 in", 1U, 99.0}, std::tuple{"23.95 in", 3U, 0.0}}) {
        Bench bench;
        bench.use("mdf-3-4");
        for (int i = 0; i < 8; ++i)
            bench.cut("Square", side, side);
        const auto layout = bench.read("sheet_layout");
        const auto &made = *first_stock(layout).member("sheets")->as<json::Array>();
        ASSERT_EQ(made.size(), sheets) << side;
        if (used > 0)
            EXPECT_EQ(number(made.front(), "used"), used);
    }
}

// trace: R-WOOD-018.TC-2
// A part keeps its grain along the sheet, one without a grain may turn.
TEST(sheet_layout, grain_keeps_a_part_from_turning) {
    const auto pieces = [](const std::string &id) {
        stock::Pieces result;
        const auto source = core::read_source(sheet(id));
        const bool grain = stock::entry_of(*source).grain;
        for (int i = 0; i < 2; ++i)
            result.all.push_back({.body = "b", .name = "Panel", .stock = source, .size = {19, 60 * INCH, 20 * INCH}, .grain = grain, .note = {}});
        return result;
    };
    const auto plywood = stock::sheet_layout(pieces("plywood-3-4"), {});
    ASSERT_TRUE(plywood);
    EXPECT_TRUE(plywood->front().layout.sheets.empty());
    EXPECT_EQ(plywood->front().layout.too_large.size(), 2U);
    const auto mdf = stock::sheet_layout(pieces("mdf-3-4"), {});
    ASSERT_TRUE(mdf);
    ASSERT_EQ(mdf->front().layout.sheets.size(), 1U);
    EXPECT_EQ(mdf->front().layout.sheets.front().panels.size(), 2U);
    const auto loose = stock::sheet_layout(pieces("plywood-3-4"), {.waste = 20, .kerf = 3.175, .keep_grain = false});
    ASSERT_TRUE(loose);
    EXPECT_EQ(loose->front().layout.sheets.size(), 1U);
}

// trace: R-WOOD-018.TC-3
TEST(sheet_layout, sixty_parts_are_laid_out_soon_well_and_the_same_way) {
    std::mt19937 random(81); // the same numbers everywhere: std::uniform_int_distribution would differ
    const auto side = [&] { return 4 + (random() % 209) * 0.125; };
    for (int round = 0; round < 10; ++round) {
        std::vector<Panel> panels;
        double area = 0;
        for (int i = 0; i < 60; ++i) {
            panels.push_back({.length = side(), .width = side(), .may_turn = i % 2 == 0});
            area += panels.back().length * panels.back().width;
        }
        const auto start = std::chrono::steady_clock::now();
        const auto once = stock::packed(panels, LONG, WIDE, KERF);
        const auto took = std::chrono::steady_clock::now() - start;
        ASSERT_TRUE(once);
        EXPECT_LT(took, std::chrono::seconds(5));
        expect_good(*once, panels);
        EXPECT_EQ(all_of(*once), all_of(*stock::packed(panels, LONG, WIDE, KERF)));
        EXPECT_LE(once->sheets.size(), std::ceil(1.4 * area / (LONG * WIDE)));
        for (const auto &sheet : once->sheets)
            EXPECT_GE(sheet.cuts.size(), std::min<std::size_t>(sheet.panels.size(), 3));
    }
}

// C3: the first three cuts are numbered, each from side to side of what is left of the sheet.
TEST(sheet_layout, the_view_has_the_first_three_cuts) {
    Bench bench;
    bench.use("mdf-3-4");
    for (int i = 0; i < 4; ++i)
        bench.cut("Panel", "30 in", "20 in");
    const auto layout = bench.read("sheet_layout");
    const auto &sheet = first_stock(layout).member("sheets")->as<json::Array>()->front();
    const auto &cuts = *sheet.member("cuts")->as<json::Array>();
    ASSERT_EQ(cuts.size(), 3U);
    const auto &first = *cuts.front().as<json::Array>();
    const double x1 = *first[0].as<double>(), y1 = *first[1].as<double>(), x2 = *first[2].as<double>(), y2 = *first[3].as<double>();
    EXPECT_TRUE((std::abs(x1) < NEAR && std::abs(x2 - LONG * INCH) < NEAR) || (std::abs(y1) < NEAR && std::abs(y2 - WIDE * INCH) < NEAR));
}

// C6, C9: a part that is too large is named, the others are laid out, and the key tells that a part changed.
TEST(sheet_layout, a_part_that_is_too_large_is_listed_and_a_change_is_told) {
    Bench bench;
    bench.use("mdf-3-4");
    bench.cut("Shelf", "30 in", "12 in");
    bench.board("Wall", {0, 100, 0}, {100, 50, 0.75});
    params_fixtures::run(bench, command("use_stock", {{"stock", sheet("mdf-3-4")}, {"parts", {json::Array{{bench.document().snapshot()->parts.back()->id}}}}}));
    const auto layout = bench.read("sheet_layout");
    const auto &large = first_stock(layout).member("tooLarge")->as<json::Array>()->front();
    EXPECT_EQ(*large.member("name")->as<std::string>(), "Wall");
    EXPECT_EQ(*large.member("size")->as<std::string>(), "100 × 50 in");
    EXPECT_EQ(first_stock(layout).member("sheets")->as<json::Array>()->size(), 1U);
    const auto key = [&](const char *view) { return *bench.read(view).member("key")->as<std::string>(); };
    const auto before = *layout.member("key")->as<std::string>();
    EXPECT_EQ(key("cut_list"), before);
    params_fixtures::run(bench, command("rename_part", {{"part", text("part-1")}, {"name", text("Upper shelf")}}));
    const auto renamed = key("cut_list"); // its label on the sheet is another one now
    EXPECT_NE(renamed, before);
    params_fixtures::run(bench, command("edit_stock_cut", {{"feature", text("stock_cut-1")}, {"length", text("31 in")}}));
    EXPECT_NE(key("cut_list"), renamed);
    EXPECT_EQ(key("cut_list"), key("sheet_layout"));
}

// C7: it can be cancelled.
TEST(sheet_layout, it_stops_when_it_is_told_to) {
    const std::vector<Panel> panels(60, {.length = 20, .width = 10, .may_turn = true});
    EXPECT_FALSE(stock::packed(panels, LONG, WIDE, KERF, [] { return true; }));
}

// trace: R-WOOD-018.TC-5
TEST(sheet_layout, the_kerf_is_that_of_the_widest_saw_until_it_is_set) {
    Bench bench;
    const auto kerf = [&] { return stock::settings_of(*bench.document().snapshot()).kerf; };
    const auto saw = [](const std::string &id, double cut) { return json::Object{{"saw", {json::Object{{"id", text(id)}, {"name", text(id)}, {"kerf", {cut}}, {"keepGrain", {true}}}}}}; };
    bench.use("mdf-3-4");
    bench.cut("Shelf", "20 in", "12 in");
    EXPECT_NEAR(kerf(), INCH / 8, 1e-9);
    bench.cut("Side", "20 in", "12 in", saw("track-saw", 1.8));
    EXPECT_EQ(kerf(), 1.8);
    bench.cut("Back", "20 in", "12 in", saw("old-saw", 4));
    EXPECT_EQ(kerf(), 4);
    params_fixtures::run(bench, command("set_cut_list", {{"kerf", {2.4}}}));
    EXPECT_EQ(kerf(), 2.4);
}
