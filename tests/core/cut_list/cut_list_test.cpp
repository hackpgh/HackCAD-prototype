// The cut list (R-WOOD-016), with the parts that a joint made longer (R-WOOD-007) and only the bodies that are cut (R-FAB-002).
#include "core/exchange/by_process.h"
#include "../turning_work.h"
#include "cut_list_work.h"

#include <string>
#include <vector>

using namespace cut_list_work;
using Lines = std::vector<std::string>;

namespace {

/** What a program that reads CSV as RFC 4180 has it takes from a text: records of fields. */
std::vector<Lines> records(const std::string &csv) {
    std::vector<Lines> all(1, Lines(1));
    bool quoted = false;
    for (std::size_t i = 0; i < csv.size(); ++i) {
        auto &field = all.back().back();
        if (quoted) {
            if (csv[i] != '"')
                field += csv[i];
            else if (i + 1 < csv.size() && csv[i + 1] == '"')
                field += csv[++i];
            else
                quoted = false;
        } else if (csv[i] == '"') {
            quoted = true;
        } else if (csv[i] == ',') {
            all.back().emplace_back();
        } else if (csv[i] == '\r' && i + 1 < csv.size() && csv[i + 1] == '\n') {
            ++i;
            all.emplace_back(1);
        } else {
            field += csv[i];
        }
    }
    all.pop_back(); // after the last line end
    return all;
}

std::string csv(const Bench &bench, bool rough = false) {
    return *bench.read("cut_list_csv", {json::Object{{"rough", {rough}}}}).member("text")->as<std::string>();
}

/** The value of a column of the first row. */
std::string field(const std::vector<Lines> &records, const std::string &column) {
    const auto at = std::ranges::find(records.at(0), column);
    return at == records[0].end() ? "no column " + column : records.at(1).at(static_cast<std::size_t>(at - records[0].begin()));
}

/** A block pulled along X, whose start and length are formulas: low and size in inches, across and up. */
std::string along_x(Bench &bench, const std::string &name, const std::string &start, const std::string &length, std::array<double, 2> low,
                    std::array<double, 2> size) {
    const auto id = bench.board(name, {0, low[0], low[1]}, {1, size[0], size[1]}, length, "right");
    if (start != "0 in")
        params_fixtures::run(bench, command("edit_extrude", {{"feature", {id}}, {"offset", text(start)}}));
    return id;
}

/** The frame of a coffee table whose length is the parameter `top_l`: four legs, two long and two short aprons with 1 in tenons. */
struct Frame {
    std::vector<std::string> legs, longs, shorts;

    explicit Frame(Bench &bench) {
        constexpr double LEG = 2.25, HIGH = 18.25, UP = 14;
        params_fixtures::run(bench, params_fixtures::add("top_l", "44 in"));
        for (const auto &[start, y] : {std::pair{"0 in", 0.0}, std::pair{"top_l - 4.25 in", 0.0}, std::pair{"top_l - 4.25 in", 17.75}, std::pair{"0 in", 17.75}})
            legs.push_back(along_x(bench, "Leg", start, "2.25 in", {y, 0}, {LEG, HIGH}));
        longs.push_back(along_x(bench, "Long apron", "2.25 in", "top_l - 6.5 in", {0.75, UP}, {0.75, 4}));
        longs.push_back(along_x(bench, "Long apron", "2.25 in", "top_l - 6.5 in", {18.5, UP}, {0.75, 4}));
        shorts.push_back(along_x(bench, "Short apron", "0.75 in", "0.75 in", {LEG, UP}, {15.5, 4}));
        shorts.push_back(along_x(bench, "Short apron", "top_l - 3.5 in", "0.75 in", {LEG, UP}, {15.5, 4}));
        params_fixtures::run(bench, joint_work::Shop::join("tenon", legs[0], longs[0], {{"length", text("1 in")}, {"all", {true}}}));
    }
};

} // namespace

// trace: R-WOOD-016.TC-1, F-WOOD-7.AC1
// Its first half.
TEST(cut_list, one_part_is_one_row_under_its_stock) {
    Bench bench;
    bench.use("mdf-3-4");
    bench.cut("Table top", "20 in", "14 in");
    EXPECT_EQ(bench.list(), (Lines{"[MDF, 3/4 in]", "Table top × 1: 3/4 in, 14 in, 20 in"}));
}

// trace: R-WOOD-016.TC-1, R-WOOD-007.TC-1, F-WOOD-7.AC6
// Its second half: the full lengths with their tenons, and the notes.
TEST(cut_list, equal_parts_are_one_row_that_follows_the_model) {
    Bench bench;
    const Frame frame(bench);
    const auto rows = bench.list();
    ASSERT_EQ(rows.size(), 4U) << rows.size();
    EXPECT_EQ(rows[1], "Leg × 4: 2 1/4 in, 2 1/4 in, 18 1/4 in");
    EXPECT_EQ(rows[2], "Long apron × 2: 3/4 in, 4 in, 39 1/2 in (+1 in tenon, 2 ends)");
    params_fixtures::run(bench, params_fixtures::edit(core::params::named(*bench.document().snapshot(), "top_l")->id, "48 in"));
    EXPECT_EQ(bench.list()[2], "Long apron × 2: 3/4 in, 4 in, 43 1/2 in (+1 in tenon, 2 ends)");
}

// trace: R-WOOD-007.TC-1
// The shelf in its dado.
TEST(cut_list, a_shelf_in_a_dado_is_listed_with_what_it_gained) {
    Bench bench;
    const auto side = bench.board("Side", {0, 0, 0}, {0.75, 10, 30});
    const auto shelf = bench.board("Shelf", {0.75, 0, 12}, {20, 10, 0.75});
    params_fixtures::run(bench, joint_work::Shop::join("dado", side, shelf, {{"depth", text("1/4 in")}}));
    const auto rows = bench.list();
    EXPECT_NE(std::ranges::find(rows, "Shelf × 1: 3/4 in, 10 in, 20 1/4 in (+1/4 in dado)"), rows.end()) << testing::PrintToString(rows);
}

// trace: R-WOOD-016.TC-2
TEST(cut_list, rough_sizes_are_for_rough_boards_only) {
    Bench bench;
    bench.use("walnut-4-4");
    bench.mill("walnut-4-4", "3/4 in");
    bench.cut("Apron", "44 in", "5.5 in");
    bench.use("plywood-3-4");
    bench.cut("Panel", "20 in", "10 in");
    params_fixtures::run(bench, command("use_stock", {{"project", {true}}}));
    bench.board("Block", {0, 200, 0}, {3, 2, 1});
    EXPECT_EQ(bench.list(), (Lines{"[Walnut 4/4]", "Apron × 1: 3/4 in, 5 1/2 in, 44 in", "[Plywood, 3/4 in]", "Panel × 1: 23/32 in, 10 in, 20 in",
                                   "[Pick a stock]", "Block × 1: 1 in, 2 in, 3 in"}));
    EXPECT_EQ(bench.list(true), (Lines{"[Walnut 4/4]", "Apron × 1: 1 in, 5 1/2 in, 45 in", "[Plywood, 3/4 in]", "Panel × 1: 23/32 in, 10 in, 20 in",
                                       "[Pick a stock]", "Block × 1: 1 in, 2 in, 3 in"}));
}

// R-WOOD-016 C3: the length runs along the grain, and the largest come first.
TEST(cut_list, the_length_runs_along_the_grain) {
    Bench bench;
    bench.use("plywood-3-4");
    bench.cut("Small", "10 in", "10 in");
    bench.cut("Across", "30 in", "12 in", {{"grain", text("width")}});
    bench.cut("Along", "30 in", "12 in", {{"angle", {30.0}}});
    EXPECT_EQ(bench.list(), (Lines{"[Plywood, 3/4 in]", "Across × 1: 23/32 in, 30 in, 12 in", "Along × 1: 23/32 in, 12 in, 30 in",
                                   "Small × 1: 23/32 in, 10 in, 10 in"}));
}

// C1: a part that was drawn is measured along its own sides, however it stands, and a mirrored one as the one it was made from.
TEST(cut_list, drawn_and_mirrored_parts_have_their_own_sizes) {
    Bench bench;
    bench.use("plywood-3-4");
    const auto across = bench.cut("Side", "30 in", "12 in", {{"grain", text("width")}, {"at", {json::Array{{200.0}, {0.0}}}}, {"angle", {20.0}}});
    const auto part = bench.document().snapshot()->parts.back()->id;
    params_fixtures::run(bench, command("add_mirror", {{"part", {part}}, {"body", {across}}, {"plane", {json::Object{{"plane", text("right")}}}}}));
    const auto rows = bench.list();
    ASSERT_EQ(rows.size(), 2U) << testing::PrintToString(rows);
    EXPECT_EQ(rows[1], "Side × 2: 23/32 in, 30 in, 12 in");
}

// trace: R-WOOD-016.TC-3
// Exact names, and nothing that a spreadsheet would run.
TEST(cut_list, a_csv_reader_gets_the_names_and_sizes_back) {
    Bench bench;
    bench.use("plywood-3-4");
    bench.cut("Shelf, \"upper\"", "24.5 in", "10 in");
    const auto all = records(csv(bench));
    ASSERT_EQ(all.size(), 2U) << csv(bench);
    EXPECT_EQ(all[0].size(), all[1].size());
    EXPECT_EQ(field(all, "Part"), "Shelf, \"upper\"");
    EXPECT_EQ(field(all, "Quantity"), "1");
    EXPECT_EQ(field(all, "Stock"), "Plywood, 3/4 in");
    EXPECT_EQ(field(all, "Length"), "24 1/2");
    EXPECT_EQ(field(all, "Length (in)"), "24.5");
    EXPECT_EQ(field(all, "Thickness"), "23/32");
    EXPECT_EQ(field(all, "Thickness (in)"), "0.719");
}

// trace: R-WOOD-016.TC-5
TEST(cut_list, a_name_that_looks_like_a_formula_stays_text) {
    for (const std::string name : {"=1+1", "+1", "-2", "@SUM(A1)", "=HYPERLINK(\"x\",\"y\")"}) {
        Bench bench;
        bench.use("mdf-3-4");
        bench.cut(name, "20 in", "10 in");
        EXPECT_EQ(field(records(csv(bench)), "Part"), "'" + name);
    }
    // Neither does a space or a line break in front hide one, and an ordinary name stays as it is.
    for (const auto &[name, written] : std::map<std::string, std::string>{{" =1+1", "'=1+1"}, {"\n=1+1", "'=1+1"}, {"Top = left", "Top = left"}}) {
        Bench bench;
        bench.use("mdf-3-4");
        bench.cut(name, "20 in", "10 in");
        EXPECT_EQ(field(records(csv(bench)), "Part"), written);
    }
}

// A project in millimetres has one column for each size.
TEST(cut_list, a_metric_file_has_millimetres) {
    Bench bench;
    bench.use("mdf-3-4");
    bench.cut("Top", "508 mm", "350 mm");
    params_fixtures::run(bench, command("set_units", {{"units", text("mm")}}));
    const auto all = records(csv(bench));
    EXPECT_EQ(field(all, "Length (mm)"), "508");
    EXPECT_EQ(field(all, "Thickness (mm)"), "19.05");
    EXPECT_EQ(field(all, "Length"), "no column Length");
}

// trace: R-FAB-002.TC-1
// Of a body of each process only the one that is cut is in the list, the order and the layout.
TEST(cut_list, only_bodies_that_are_cut_are_listed) {
    Bench bench;
    bench.use("mdf-3-4");
    for (const std::string process : {"cut", "print", "laser", "cnc", "cast", "bought", "ref"}) {
        const auto body = bench.cut("The " + process, "20 in", "10 in");
        if (process != "cut")
            bench.process(body, process);
    }
    EXPECT_EQ(bench.list(), (Lines{"[MDF, 3/4 in]", "The cut × 1: 3/4 in, 10 in, 20 in"}));
    EXPECT_EQ(number(bench.bought("MDF, 3/4 in"), "parts"), 1);
    const auto layout = bench.read("sheet_layout");
    const auto &sheets = *layout.member("stocks")->as<json::Array>()->front().member("sheets")->as<json::Array>();
    ASSERT_EQ(sheets.size(), 1U);
    EXPECT_EQ(sheets.front().member("parts")->as<json::Array>()->size(), 1U);
}

// trace: R-WOOD-016.TC-6
// A pattern makes one body of all its copies.
TEST(cut_list, copies_of_a_pattern_are_counted) {
    Bench bench;
    bench.use("mdf-3-4");
    const auto shelf = bench.cut("Shelf", "20 in", "10 in");
    const auto part = bench.document().snapshot()->parts.back()->id;
    params_fixtures::run(bench, command("add_pattern", {{"part", {part}}, {"body", {shelf}}, {"items", text("body")}, {"kind", text("linear")},
                                                        {"direction1", {json::Array{{0.0}, {0.0}, {1.0}}}}, {"count1", {4.0}}, {"spacing1", text("8 in")}}));
    EXPECT_EQ(bench.list(), (Lines{"[MDF, 3/4 in]", "Shelf × 4: 3/4 in, 10 in, 20 in"}));
    EXPECT_EQ(number(bench.bought("MDF, 3/4 in"), "parts"), 4);
}

// trace: R-WOOD-016.TC-6
// A turned part is cut as its square blank.
TEST(cut_list, a_turned_part_is_listed_by_its_blank) {
    turning_work::Lathe lathe;
    lathe.start();
    lathe.draw({{0, 0}, {1, 0}, {1, 18.25}, {0, 18.25}});
    params_fixtures::run(lathe, command("add_turning", {{"sketch", text("sketch-1")}}));
    const auto pieces = stock::pieces_of(*lathe.document().snapshot());
    ASSERT_EQ(pieces.all.size(), 1U);
    EXPECT_NEAR(pieces.all[0].size.length / INCH, 18.25, 1e-6);
    EXPECT_NEAR(pieces.all[0].size.width / INCH, 2.25, 1e-6);
    EXPECT_NEAR(pieces.all[0].size.thickness / INCH, 2.25, 1e-6);
}

// trace: R-WOOD-016.TC-6
// The boards of a glued-up panel are what is cut (R-WOOD-010), not the panel.
TEST(cut_list, a_glued_up_panel_is_listed_as_its_boards) {
    Bench bench;
    bench.use("walnut-4-4");
    bench.mill("walnut-4-4", "3/4 in");
    params_fixtures::run(bench, command("add_glue_up", {{"length", text("44 in")}, {"width", text("22 in")}, {"name", text("Top")}}));
    EXPECT_EQ(bench.list(), (Lines{"[Walnut 4/4]", "Top, board × 4: 3/4 in, 5 1/2 in, 44 in"}));
}

// F-WOOD-8: the group `cut` of an export by process writes the list as a file.
TEST(cut_list, the_export_by_process_has_the_file) {
    Bench bench;
    bench.use("mdf-3-4");
    bench.cut("Top", "20 in", "14 in");
    const auto model = bench.document().snapshot();
    const auto &makers = core::exchange::built_in_makers();
    const core::exchange::ProcessJob job{.model = model, .groups = {{.process = "cut", .bodies = {}}}, .project = "table"};
    const auto plan = core::exchange::plan_by_process(job, makers);
    ASSERT_TRUE(plan);
    ASSERT_EQ(plan->front().files.size(), 1U);
    EXPECT_EQ(plan->front().files.front().name, "cut-list.csv");
    EXPECT_EQ(std::get<std::string>(plan->front().files.front().bytes({})), stock::csv_text(*model));
}

// The settings are one entry of the undo list, and refuse what is none.
TEST(cut_list, its_settings_are_kept_with_the_project) {
    Bench bench;
    EXPECT_EQ(params_fixtures::refusal(bench, command("set_cut_list", {{"waste", {120.0}}})), "The waste must be from 0 to 100 percent.");
    EXPECT_NE(params_fixtures::refusal(bench, command("set_cut_list", {{"kerf", {-1.0}}})), "");
    EXPECT_NE(params_fixtures::refusal(bench, command("set_cut_list", {{"kerf", {26.0}}})), "");
    params_fixtures::run(bench, command("set_cut_list", {{"waste", {30.0}}, {"kerf", {2.4}}, {"keepGrain", {false}}}));
    const auto settings = stock::settings_of(*bench.document().snapshot());
    EXPECT_EQ(settings.waste, 30);
    EXPECT_EQ(settings.kerf, 2.4);
    EXPECT_FALSE(settings.keep_grain);
    const auto back = core::from_json(core::to_json(*bench.document().snapshot()));
    EXPECT_EQ(stock::settings_of(std::get<core::Model>(back)).kerf, 2.4);
    ASSERT_TRUE(bench.undo());
    EXPECT_EQ(stock::settings_of(*bench.document().snapshot()).waste, 20);
}
