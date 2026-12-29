// Datums and geometric tolerances (R-DRW-011): what fits which face, and what happens when a face goes.
#include "core/files.h"
#include "core/json.h"

#include <algorithm>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "drawing_parts.h"
#include "drawing_work.h"
#include "marked_plate.h"

namespace {

using commands::make;
using namespace drawings;
using marked::bore;
using marked::datum;
using marked::flat;
using List = std::vector<std::string>;

std::string tolerance(const std::string &face, const std::string &characteristic, const std::string &value, const std::string &datums = "") {
    return make("add_geometric_tolerance", R"({"sheet":"sheet-1","face":)" + face + R"(,"characteristic":")" + characteristic + R"(","value":)" + value +
                                               (datums.empty() ? "" : R"(,"datums":[)" + datums + "]") + "}");
}

struct Plate : commands::Work {
    explicit Plate(const std::vector<std::string> &part = marked::plate_with_bore()) {
        for (const auto &command : part)
            good(command);
        good(make("add_sheet", R"({"parts":["part-1"],"size":"A3","projection":"third","layout":"shop","scale":1,"views":[)" + view_at("front", 90, 80) + "," +
                                   view_at("top", 90, 180) + "," + view_at("right", 200, 80) + "]}"));
    }
    std::string top() const { return flat(model(), 30, 30, 20); }
    std::string bottom() const { return flat(model(), 30, 30, 0); }

    json::Value read(const std::string &more = "") const {
        auto result = core::apart_views().at("sheet")(model(), args(R"({"sheet":"sheet-1")" + more + "}"), {});
        EXPECT_EQ(schema::check(result, *schema::definition("view:sheet")).value_or(""), "");
        return result;
    }
    json::Array frames(const std::string &more = "") const {
        json::Array all;
        const auto sheet = read(more);
        for (const auto &one : array(sheet, "symbols"))
            if (text(one, "kind") == "geometric_tolerance")
                all.push_back(one);
        return all;
    }
    /** The view `geometric_tolerance`. */
    json::Value about(const std::string &wish) const {
        EXPECT_EQ(schema::check(args(wish), *schema::definition("query:geometric_tolerance")).value_or(""), "");
        auto result = drawings::read(model(), "geometric_tolerance", wish);
        EXPECT_EQ(schema::check(result, *schema::definition("view:geometric_tolerance")).value_or(""), "") << json::write(result);
        return result;
    }
    /** The letters of the datums, in the order of their marks. */
    List letters() const {
        List all;
        const auto marks = marked::marks(model());
        for (const auto &one : array(marks, "faces"))
            if (const auto letter = text(one, "datum"); !letter.empty())
                all.push_back(letter);
        return all;
    }
};

TEST(GeometricTolerance, fitsItsFaceAndHasItsDatums) { // R-DRW-011 TC-1
    Plate work;
    work.good(datum(work.bottom()));
    EXPECT_EQ(work.letters(), List{"A"});
    work.good(tolerance(work.top(), "flatness", "0.05"));
    work.good(tolerance(bore(work.model()), "circularity", "0.02"));
    work.good(tolerance(bore(work.model()), "position", "0.1", "\"A\""));
    const auto frames = work.frames();
    ASSERT_EQ(frames.size(), 3U);
    EXPECT_EQ(text(frames[2], "text"), "Position ⌀0.1 to A");
    for (const auto &one : frames)
        EXPECT_EQ(text(one, "state"), "ok") << text(one, "message");

    const auto kept = core::write(work.model());
    EXPECT_NE(work.run(tolerance(bore(work.model()), "flatness", "0.05")).find("flat faces"), std::string::npos);
    EXPECT_NE(work.run(tolerance(work.top(), "circularity", "0.05")).find("round faces"), std::string::npos);
    EXPECT_NE(work.run(tolerance(work.top(), "position", "0.05", "\"A\"")).find("axis"), std::string::npos);
    EXPECT_NE(work.run(tolerance(bore(work.model()), "position", "0.1")).find("datum"), std::string::npos);
    EXPECT_NE(work.run(tolerance(bore(work.model()), "runout", "0.1")).find("datum"), std::string::npos);
    EXPECT_NE(work.run(tolerance(work.top(), "flatness", "0.1", "\"A\"")).find("no datum"), std::string::npos);
    EXPECT_NE(work.run(tolerance(work.top(), "flatness", "0")).find("more than 0"), std::string::npos);
    EXPECT_NE(work.run(tolerance(work.top(), "flatness", "-1")).find("more than 0"), std::string::npos);
    EXPECT_NE(work.run(tolerance(work.bottom(), "parallelism", "0.1", "\"A\"")).find("itself"), std::string::npos);
    EXPECT_NE(work.run(tolerance(work.top(), "perpendicularity", "0.1", "\"A\"")).find("not square"), std::string::npos);
    EXPECT_NE(work.run(tolerance(work.top(), "parallelism", "0.1", "\"B\"")).find("B"), std::string::npos) << "no such datum";
    EXPECT_EQ(core::write(work.model()), kept);
    work.good(tolerance(work.top(), "parallelism", "0.1", "\"A\""));
    work.good(tolerance(bore(work.model()), "perpendicularity", "0.1", "\"A\""));
}

TEST(GeometricTolerance, theAxisOfABoreIsADatumForRunout) { // C1, C3
    Plate work;
    work.good(datum(bore(work.model())));
    work.good(tolerance(work.top(), "runout", "0.05", "\"A\""));
    ASSERT_EQ(work.frames().size(), 1U);
    EXPECT_EQ(text(work.frames().at(0), "text"), "Runout 0.05 to A") << "no diameter sign";
    work.good(datum(work.bottom()));
    EXPECT_NE(work.run(tolerance(work.top(), "runout", "0.05", "\"B\"")).find("round"), std::string::npos);
}

TEST(GeometricTolerance, whatNobodyCouldMeasureIsRefused) { // R-DRW-011 TC-4
    Plate work;
    work.good(datum(work.bottom()));
    work.good(datum(flat(work.model(), 30, 0, 10)));
    const auto kept = core::write(work.model());
    EXPECT_EQ(work.run(tolerance(work.top(), "perpendicularity", "0.1", "\"A\"")), "This face is not square to datum A");
    EXPECT_EQ(work.run(tolerance(work.top(), "parallelism", "0.1", "\"B\"")), "This face is not parallel to datum B");
    EXPECT_EQ(work.run(tolerance(work.top(), "runout", "0.1", "\"A\"")), "Runout is measured while the part turns · Datum A must be a round face");
    EXPECT_EQ(work.run(tolerance(bore(work.model()), "position", "0.1", "\"A\",\"A\"")), "Datum A is in the frame twice");
    EXPECT_EQ(core::write(work.model()), kept);
    const auto sheet = work.read();
    EXPECT_EQ(text(array(sheet, "notes")[0], "text"), "Geometric tolerances and datums: ASME Y14.5-2018");
}

TEST(GeometricTolerance, lettersOfDatumsSkipThoseLikeNumbers) { // C1
    std::vector<std::string> part = marked::plate_with_bosses();
    Plate work(part);
    const std::vector<std::vector<double>> places{{30, 30, 0}, {30, 30, 20}, {30, 0, 10}, {30, 60, 10}, {0, 30, 10}, {60, 30, 10}, {8, 8, 25}, {8, 52, 25}, {52, 8, 25}, {52, 52, 25}};
    for (const auto &at : places)
        work.good(datum(flat(work.model(), at[0], at[1], at[2])));
    EXPECT_EQ(work.letters(), (List{"A", "B", "C", "D", "E", "F", "G", "H", "J", "K"}));
    EXPECT_EQ(work.run(datum(bore(work.model()), R"(,"letter":"I")")), "The name of a datum is a letter from A to Z, but not I, O or Q");
    EXPECT_EQ(work.run(datum(bore(work.model()), R"(,"letter":"A")")), "Another face is datum A already");
    EXPECT_EQ(work.run(datum(flat(work.model(), 30, 30, 0))), "This face is datum A already");
}

/** The plate drawn as an outline, so that a side can be replaced. */
std::vector<std::string> drawn_plate() {
    return {commands::part("Plate"), outline({{0, 0}, {60, 0}, {60, 40}, {0, 40}}),
            make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":20})"),
            make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":10,"through":true,"face":)" + marked::TOP + R"(,"positions":[{"x":30,"y":20}]})")};
}

TEST(GeometricTolerance, waitsInAmberWhenItsDatumIsGone) { // R-DRW-011 TC-3
    Plate work(drawn_plate());
    const auto hole = marked::face(work.model(), kernel::Form::cylinder, {}, 5);
    work.good(datum(flat(work.model(), 30, 20, 0)));
    work.good(datum(flat(work.model(), 30, 0, 10)));
    work.good(tolerance(hole, "position", "0.1", R"("A","B")"));
    ASSERT_EQ(work.frames().size(), 1U);
    EXPECT_EQ(text(work.frames().at(0), "text"), "Position ⌀0.1 to A, B");
    // The front side is cut away in a slope: its face is gone, a new one is there.
    work.good(make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":20},)"
                                     R"("entities":[{"id":"line-1","kind":"line","start":[-10,-10],"end":[80,-10]},{"id":"line-2","kind":"line","start":[80,-10],"end":[80,12]},)"
                                     R"({"id":"line-3","kind":"line","start":[80,12],"end":[-10,2]},{"id":"line-4","kind":"line","start":[-10,2],"end":[-10,-10]}],"constraints":[]})"));
    work.good(make("add_extrude", R"({"part":"part-1","sketch":"sketch-2","regions":["line-1+line-2+line-3+line-4"],"operation":"cut","body":"extrude-1","reverse":true,"distance":20})"));
    auto frames = work.frames();
    ASSERT_EQ(frames.size(), 1U) << "it is kept";
    EXPECT_EQ(text(frames[0], "state"), "lost");
    EXPECT_EQ(text(frames[0], "message"), "Datum B is gone");
    const auto exported = R"(,"exported":true)";
    EXPECT_TRUE(work.frames(exported).empty());
    const auto paper = work.read(exported);
    EXPECT_EQ(array(paper, "leftOut").size(), 1U);
    const auto about = work.about(R"({"sheet":"sheet-1","tolerance":"geometric-tolerance-1"})");
    EXPECT_EQ(text(about, "missing"), "B");

    work.good(datum(flat(work.model(), 30, 40, 10), R"(,"letter":"B")"));
    frames = work.frames(exported);
    ASSERT_EQ(frames.size(), 1U);
    EXPECT_EQ(text(frames[0], "state"), "ok") << text(frames[0], "message");
}

TEST(GeometricTolerance, waitsWhenItsOwnFaceIsGone) { // C6
    Plate work(marked::plate_with_bosses());
    work.good(tolerance(flat(work.model(), 8, 8, 25), "flatness", "0.05"));
    work.good(make("delete_feature", R"({"feature":"extrude-2"})"));
    ASSERT_EQ(work.frames().size(), 1U);
    EXPECT_EQ(text(work.frames().at(0), "message"), "The face this belongs to is gone");
    EXPECT_TRUE(work.frames(R"(,"exported":true)").empty());
    work.good(make("set_geometric_tolerance", R"({"sheet":"sheet-1","tolerance":"geometric-tolerance-1","face":)" + work.bottom() + "}"));
    EXPECT_EQ(text(work.frames().at(0), "state"), "ok");
}

TEST(GeometricTolerance, isChangedMovedAndRemoved) {
    Plate work;
    work.good(datum(work.bottom()));
    work.good(tolerance(work.top(), "parallelism", "0.1", "\"A\""));
    const std::string of = R"({"sheet":"sheet-1","tolerance":"geometric-tolerance-1")";
    work.good(make("set_geometric_tolerance", of + R"(,"value":0.2})"));
    EXPECT_EQ(text(work.frames().at(0), "text"), "Parallelism 0.2 to A");
    work.good(make("move_geometric_tolerance", of + R"(,"at":{"x":150,"y":250}})"));
    const auto frame = work.frames()[0];
    EXPECT_NEAR(number(*frame.member("rect"), "x"), 150, CLOSE);
    EXPECT_NEAR(number(*frame.member("rect"), "y") + number(*frame.member("rect"), "height"), 250, CLOSE);
    const auto kept = core::write(work.model());
    const auto opened = core::open_bytes(core::pack(work.model(), nullptr), "plate.hackcad");
    ASSERT_TRUE(std::holds_alternative<core::Project>(opened));
    EXPECT_EQ(core::write(std::get<core::Project>(opened).model), kept);
    work.good(make("remove_geometric_tolerance", of + "}"));
    EXPECT_TRUE(work.frames().empty());
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(core::write(work.model()), kept);
}

TEST(GeometricTolerance, thePanelIsToldWhatFits) { // SCR-DRAW-01 E8
    Plate work;
    work.good(datum(work.bottom()));
    const auto about = work.about(R"({"face":)" + bore(work.model()) + "}");
    List fits;
    for (const auto &one : array(about, "characteristics"))
        if (text(one, "message").empty())
            fits.push_back(text(one, "id"));
    EXPECT_EQ(fits, (List{"circularity", "perpendicularity", "parallelism", "position", "runout"}));
    ASSERT_EQ(array(about, "datums").size(), 1U);
    EXPECT_EQ(text(array(about, "datums")[0], "letter"), "A");
    for (const auto &one : array(about, "characteristics")) {
        const auto &picture = *one.member("picture");
        EXPECT_FALSE(array(picture, "lines").empty() && array(picture, "circles").empty()) << text(one, "id");
    }
}

TEST(GeometricTolerance, takesItsValueAsAFormula) { // C5
    Plate work;
    work.good(tolerance(work.top(), "flatness", "\"0.05*2\""));
    EXPECT_EQ(text(work.frames().at(0), "text"), "Flatness 0.1");
    EXPECT_EQ(text(work.frames().at(0), "characteristic"), "flatness");
    const std::string of = R"({"sheet":"sheet-1","tolerance":"geometric-tolerance-1","value":)";
    work.good(make("set_geometric_tolerance", of + R"("0.01 in"})"));
    EXPECT_EQ(text(work.frames().at(0), "text"), "Flatness 0.254");
}

TEST(GeometricTolerance, aViewOffersTheFacesItShowsFromTheSide) {
    Plate work;
    work.good(marked::mark({work.top()}));
    const auto edges = drawings::read(work.model(), "sheet_edges", R"({"sheet":"sheet-1"})");
    EXPECT_EQ(schema::check(edges, *schema::definition("view:sheet_edges")).value_or(""), "");
    std::size_t in_top = 0, marked_in_front = 0;
    for (const auto &one : array(edges, "views"))
        for (const auto &face : array(one, "faces")) {
            in_top += text(one, "view") == "top";
            marked_in_front += text(one, "view") == "front" && face.member("finish") && number(face, "finish") == 3.2;
        }
    EXPECT_EQ(in_top, 5U) << "the four sides and the bore";
    EXPECT_EQ(marked_in_front, 1U);
}

} // namespace
