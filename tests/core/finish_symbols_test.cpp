// The general tolerance and the finish symbols of a drawing (R-DRW-010).
#include "core/json.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "drawing_parts.h"
#include "drawing_work.h"
#include "marked_plate.h"
#include "sheet_work.h"

namespace {

using commands::make;
using namespace drawings;
using marked::bore;
using marked::flat;
using marked::mark;
using List = std::vector<std::string>;

std::string shop_sheet(const std::string &views) {
    return make("add_sheet", R"({"parts":["part-1"],"size":"A3","projection":"third","layout":"shop","scale":1,"views":[)" + views + "]}");
}

/** A sheet as it is read, which must fit the schema. */
json::Value sheet_now(const core::Model &model, const std::string &more = "") {
    auto result = core::apart_views().at("sheet")(model, args(R"({"sheet":"sheet-1")" + more + "}"), {});
    EXPECT_EQ(schema::check(result, *schema::definition("view:sheet")).value_or(""), "");
    return result;
}

/** The symbols of a kind as `view text`, sorted. */
List symbols(const json::Value &sheet, const std::string &kind) {
    List all;
    for (const auto &one : array(sheet, "symbols"))
        if (text(one, "kind") == kind)
            all.push_back(text(one, "view") + " " + text(one, "text"));
    std::sort(all.begin(), all.end());
    return all;
}

struct Plain : commands::Work {
    explicit Plain(const std::string &units) {
        good(make("set_units", R"({"units":")" + units + "\"}"));
        good(commands::part("Plate"));
        good(commands::extrude("part-1", 60, 40, 10));
        good(shop_sheet(view_at("front", 120, 80)));
    }
};

TEST(FinishSymbols, theGeneralToleranceIsInTheTitleBlock) { // R-DRW-010 TC-1
    Plain mm("mm"), inch("in_decimals");
    EXPECT_EQ(cell(sheet_now(mm.model()), "tolerance"), "Unless stated: ±0.1 mm, angles ±0.5°");
    EXPECT_EQ(cell(sheet_now(inch.model()), "tolerance"), "Unless stated: ±0.005 in, angles ±0.5°");

    const auto edge = [&](const std::string &line, const std::string &end) {
        return R"([{"kind":"edge","feature":"extrude-1","path":"extrude-1/)" + line + "/side+extrude-1/region(line-1,line-2,line-3,line-4)/" + end + "\"}]";
    };
    mm.good(make("add_dimension", R"({"sheet":"sheet-1","view":"front","of":)" + edge("line-1", "start") + R"(,"at":{"x":120,"y":60}})"));
    mm.good(make("add_dimension", R"({"sheet":"sheet-1","view":"front","of":)" + edge("line-1", "end") + R"(,"at":{"x":120,"y":100}})"));
    mm.good(make("set_sheet_tolerance", R"({"sheet":"sheet-1","dimension":"dimension-2","type":"plusMinus","upper":"0.02"})"));
    mm.good(make("set_title_cell", R"({"sheet":"sheet-1","cell":"tolerance","text":"Unless stated: ±0.2 mm, angles ±0.5°"})"));
    const auto sheet = sheet_now(mm.model());
    EXPECT_EQ(cell(sheet, "tolerance"), "Unless stated: ±0.2 mm, angles ±0.5°");
    EXPECT_EQ(cell(sheet_now(inch.model()), "tolerance"), "Unless stated: ±0.005 in, angles ±0.5°");
    const auto &dimensions = array(sheet, "dimensions");
    ASSERT_EQ(dimensions.size(), 2U);
    EXPECT_EQ(text(dimensions[0], "text"), "60") << "a plain one shows no tolerance";
    EXPECT_NE(text(dimensions[1], "text").find("±0.02"), std::string::npos) << text(dimensions[1], "text");
}

struct Marked : commands::Work {
    Marked() {
        for (const auto &command : marked::plate_with_bore())
            good(command);
        good(mark({flat(model(), 30, 30, 0)}));
        good(mark({bore(model())}));
        good(shop_sheet(view_at("front", 90, 80) + "," + view_at("top", 90, 180)));
        good(make("add_section", R"({"sheet":"sheet-1","view":"top","from":{"x":50,"y":180},"to":{"x":130,"y":180},"at":{"x":250,"y":180}})"));
    }
    List finishes() const { return symbols(sheet_now(model()), "finish"); }
};

/** The marks without the views they are in. */
List texts(const List &all) {
    List result;
    for (const auto &one : all)
        result.push_back(one.substr(one.find(' ') + 1));
    return result;
}

TEST(FinishSymbols, eachMarkedFaceHasOneAndItFollowsTheMark) { // R-DRW-010 TC-2
    Marked work;
    EXPECT_EQ(texts(work.finishes()), (List{"Ra 3.2", "Ra 3.2"}));
    work.good(mark({flat(work.model(), 30, 30, 0)}, R"(,"finish":1.6)"));
    auto now = texts(work.finishes());
    std::sort(now.begin(), now.end());
    EXPECT_EQ(now, (List{"Ra 1.6", "Ra 3.2"}));
    work.good(make("unmark_machined", R"({"faces":[)" + bore(work.model()) + "]}"));
    EXPECT_EQ(texts(work.finishes()), (List{"Ra 1.6"}));
}

TEST(FinishSymbols, touchTheirFaceAndCoverNothing) { // C4
    Marked work;
    const auto sheet = sheet_now(work.model());
    const auto &all = array(sheet, "symbols");
    ASSERT_EQ(all.size(), 2U);
    EXPECT_FALSE(overlap(*all[0].member("rect"), *all[1].member("rect")));
    for (const auto &one : all) {
        EXPECT_EQ(text(one, "state"), "ok");
        EXPECT_FALSE(array(one, "lines").empty());
        for (const auto &dimension : array(sheet, "dimensions"))
            EXPECT_FALSE(overlap(*one.member("rect"), *dimension.member("rect")));
        EXPECT_FALSE(overlap(*one.member("rect"), *sheet.member("titleBlock")->member("rect")));
    }
    ASSERT_EQ(array(sheet, "notes").size(), 1U);
    EXPECT_NE(text(array(sheet, "notes")[0], "text").find("ISO 1302"), std::string::npos);
    EXPECT_TRUE(array(sheet, "notShown").empty());
}

TEST(FinishSymbols, oneOnALeaderStandsOnNoOtherLine) { // C4: on the line of another face it would be about that one
    commands::Work work;
    for (const auto &command : marked::plate_with_bore())
        work.good(command);
    work.good(mark({bore(work.model())}));
    work.good(shop_sheet(view_at("top", 90, 180))); // the bore only as a circle, below the line of the plate at 210
    const auto sheet = sheet_now(work.model());
    const auto &all = array(sheet, "symbols");
    ASSERT_EQ(all.size(), 1U);
    int level = 0;
    for (const auto &line : array(all[0], "lines")) {
        const auto &ends = *line.as<json::Array>();
        const double from = *ends[1].as<double>(), to = *ends[3].as<double>();
        if (from != to) // the shelf and the two lines of the symbol above it are level
            continue;
        ++level;
        EXPECT_GT(std::abs(from - 210), 1) << from;
        EXPECT_GT(std::abs(from - 150), 1) << from;
    }
    EXPECT_EQ(level, 3);
}

TEST(FinishSymbols, aFaceThatNoViewShowsFromTheSideIsNamed) {
    commands::Work work;
    for (const auto &command : marked::plate_with_bore())
        work.good(command);
    work.good(mark({flat(work.model(), 30, 30, 20)}));
    work.good(shop_sheet(view_at("top", 90, 180)));
    const auto sheet = sheet_now(work.model());
    EXPECT_TRUE(array(sheet, "symbols").empty());
    EXPECT_EQ(array(sheet, "notShown").size(), 1U);
}

} // namespace
