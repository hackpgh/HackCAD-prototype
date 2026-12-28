// The lumber order (R-WOOD-017).
#include "core/stock/lumber_order.h"
#include "cut_list_work.h"

#include <string>
#include <vector>

using namespace cut_list_work;

namespace {

void waste(Bench &bench, double percent) { params_fixtures::run(bench, command("set_cut_list", {{"waste", {percent}}})); }

/** A coffee table: a top of walnut boards, walnut aprons, legs of 12/4 maple and an insert of 1/8 in maple. */
struct CoffeeTable : Bench {
    CoffeeTable() {
        use("walnut-4-4");
        mill("walnut-4-4", "3/4 in");
        for (int i = 0; i < 4; ++i)
            cut("Top board", "44 in", "5.5 in");
        for (int i = 0; i < 2; ++i)
            cut("Long apron", "39.5 in", "4 in");
        for (int i = 0; i < 2; ++i)
            cut("Short apron", "17.5 in", "4 in");
        use("maple-12-4");
        mill("maple-12-4", "2.25 in", "square");
        for (int i = 0; i < 4; ++i)
            cut("Leg", "18.25 in", "2.25 in");
        use(rough("maple-1-8", "Maple 1/8", 0.125));
        cut("Insert", "6 in", "6 in");
    }
};

} // namespace

// trace: R-WOOD-017.TC-1, F-WOOD-7.AC2
TEST(lumber_order, a_coffee_table_is_bought_in_board_feet_and_by_the_piece) {
    const CoffeeTable table;
    const auto walnut = table.bought("Walnut 4/4");
    EXPECT_EQ(*walnut.member("buy")->as<std::string>(), "feet");
    EXPECT_NEAR(number(walnut, "net"), 10.153, 0.0005);
    EXPECT_NEAR(number(walnut, "exact"), 12.183, 0.0005);
    EXPECT_EQ(number(walnut, "count"), 12);
    EXPECT_EQ(number(walnut, "parts"), 8);
    const auto maple = table.bought("Maple 12/4");
    EXPECT_NEAR(number(maple, "net"), 4.8125, 0.0005);
    EXPECT_EQ(number(maple, "count"), 6);
    const auto thin = table.bought("Maple 1/8");
    EXPECT_EQ(*thin.member("buy")->as<std::string>(), "pieces");
    EXPECT_EQ(number(thin, "count"), 1);
    const auto &blank = thin.member("blanks")->as<json::Array>()->front();
    EXPECT_EQ(*blank.member("width")->member("text")->as<std::string>(), "8 in");
    EXPECT_EQ(*blank.member("length")->member("text")->as<std::string>(), "8 in");
}

// trace: R-WOOD-017.TC-2
TEST(lumber_order, the_waste_follows_the_grade_or_a_number) {
    CoffeeTable table;
    EXPECT_EQ(*table.read("lumber_order").member("settings")->member("grade")->as<std::string>(), "fas");
    waste(table, 30);
    EXPECT_EQ(number(table.bought("Walnut 4/4"), "count"), 13);
    EXPECT_EQ(*table.read("lumber_order").member("settings")->member("grade")->as<std::string>(), "common");
    waste(table, 0);
    EXPECT_EQ(number(table.bought("Walnut 4/4"), "count"), 10);
    EXPECT_FALSE(table.read("lumber_order").member("settings")->member("grade"));
    EXPECT_NE(params_fixtures::refusal(table, command("set_cut_list", {{"waste", {120.0}}})), "");
}

// trace: R-WOOD-017.TC-3
TEST(lumber_order, boards_are_counted_by_length_and_sheets_by_the_layout) {
    Bench bench;
    bench.use("softwood-2x4");
    for (int i = 0; i < 5; ++i)
        bench.cut("Stud", "31 in", "3.5 in");
    bench.use("mdf-3-4");
    for (int i = 0; i < 2; ++i)
        bench.cut("Panel", "90 in", "40 in");
    const auto studs = bench.bought("Softwood 2×4");
    EXPECT_EQ(*studs.member("buy")->as<std::string>(), "lengths");
    EXPECT_EQ(number(studs, "count"), 2);
    EXPECT_NEAR(number(studs, "net"), 2 * 5.3333, 0.001);
    EXPECT_EQ(number(bench.bought("MDF, 3/4 in"), "count"), 2);
}

TEST(lumber_order, a_saw_cut_lies_between_two_parts_only) {
    EXPECT_EQ(stock::lengths_for({31, 31, 31}, 93.25, 0.125), 1U);
    EXPECT_EQ(stock::lengths_for({31, 31, 31}, 93.24, 0.125), 2U);
    EXPECT_EQ(stock::lengths_for({96}, 96, 0.125), 1U);
    EXPECT_EQ(stock::lengths_for({}, 96, 0.125), 0U);
}

// C4: a little is still a board foot.
TEST(lumber_order, at_least_one_board_foot_is_bought) {
    Bench bench;
    bench.use("walnut-4-4");
    bench.cut("Peg", "2 in", "1 in");
    EXPECT_EQ(number(bench.bought("Walnut 4/4"), "count"), 1);
}

// NHLA rule 16: rough lumber thinner than an inch is measured as an inch.
TEST(lumber_order, three_quarter_rough_lumber_counts_as_an_inch) {
    const auto stock = core::read_source(rough("oak-3-4", "Oak 3/4", 0.75));
    EXPECT_NEAR(stock::rough_feet({.body = "b", .name = "B", .stock = stock, .size = {0.625 * INCH, 6 * INCH, 23 * INCH}, .grain = true, .note = {}}), 1, 1e-9);
}

// trace: R-WOOD-017.TC-5
TEST(lumber_order, a_part_larger_than_its_stock_is_named) {
    Bench bench;
    bench.use("walnut-4-4");
    bench.cut("Rail", "24 in", "4 in");
    bench.board("Beam", {0, 100, 0}, {200, 4, 0.75});
    params_fixtures::run(bench, command("use_stock", {{"stock", sheet("walnut-4-4")}, {"parts", {json::Array{{bench.document().snapshot()->parts.back()->id}}}}}));
    const auto line = bench.bought("Walnut 4/4");
    const auto &large = *line.member("tooLarge")->as<json::Array>();
    ASSERT_EQ(large.size(), 1U);
    EXPECT_EQ(*large[0].as<std::string>(), "Beam");
}
