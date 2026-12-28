// Tolerances on dimensions (R-MACH-002) and the fits of ISO 286 (R-MACH-003): what a size allows, what is refused, what a drawing
// says, and what stays when a size, a unit or a parameter changes.
#include "core/bodies.h"
#include "core/files.h"
#include "core/json.h"
#include "core/queries.h"
#include "core/session.h"
#include "core/tolerance/commands.h"
#include "core/tolerance/iso286.h"
#include "core/tolerance/tolerance.h"

#include <cmath>
#include <map>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "bore_and_pin.h"
#include "commands.h"
#include "drawing_parts.h"
#include "drawing_work.h"
#include "params_fixtures.h"
#include "sheet_work.h"
#include "solids.h"
#include "turning_work.h"

namespace {

using commands::make;
using commands::Work;

const std::string TOP = R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})";

/** What the view `tolerance` says, which must fit the schema. */
json::Value seen(const core::Model &model, const std::string &args) {
    const auto wish = *json::parse(args);
    EXPECT_EQ(schema::check(wish, *schema::definition("query:tolerance")).value_or(""), "");
    const core::Session session{core::Project{model, nullptr}};
    for (const auto &one : core::tolerance::views())
        if (std::string_view(one.name) == "tolerance") {
            const auto result = one.read(session, wish);
            EXPECT_EQ(schema::check(result, *schema::definition("view:tolerance")).value_or(""), "") << json::write(result);
            return result;
        }
    ADD_FAILURE() << "no view";
    return {};
}
std::string member(const json::Value &value, const std::string &name) {
    const auto *found = value.member(name);
    const auto *text = found ? found->as<std::string>() : nullptr;
    return text ? *text : "";
}
/** `smallest to largest` of a member of a view. */
std::string span(const json::Value &value, const std::string &name) {
    const auto *found = value.member(name);
    return found ? member(*found, "smallest") + " to " + member(*found, "largest") : "";
}
std::string size_of(const std::string &feature, const std::string &field, const std::string &more = "") {
    return R"({"feature":")" + feature + R"(","field":")" + field + "\"" + more + "}";
}
std::string set(const std::string &feature, const std::string &field, const std::string &more) { return make("set_tolerance", size_of(feature, field, "," + more)); }

/** A plate 60 x 40 x 22 with a bore of 22 through it, and a pin of 22 whose sketch has the diameter `across` and the free length `edge`. */
Work bore_and_pin() {
    Work work;
    for (const auto &command : bore_and_pin_commands())
        work.good(command);
    return work;
}

double volume(const core::Model &model, const std::string &body) {
    const auto shape = core::shape(model, body);
    if (!shape || !*shape) {
        ADD_FAILURE() << "no shape of " << body;
        return 0;
    }
    return solids::measured(**shape).volume;
}

/** What `deviations_of` refuses a size or a code with. */
std::string refusal(const std::string &code, double size) {
    const auto found = core::tolerance::deviations_of(code, size);
    const auto *why = std::get_if<std::string>(&found);
    return why ? *why : "none";
}
std::pair<long, long> microns(const std::string &code, double size) {
    const auto found = core::tolerance::deviations_of(code, size);
    if (const auto *why = std::get_if<std::string>(&found)) {
        ADD_FAILURE() << *why;
        return {};
    }
    const auto &both = std::get<core::tolerance::Deviations>(found);
    return {std::lround(both.upper * 1000), std::lround(both.lower * 1000)};
}

// R-MACH-002 TC-1: C1, C2, C3, C5
TEST(tolerance, the_allowed_sizes_follow_the_type_and_the_size) {
    auto work = bore_and_pin();
    const auto before = volume(work.model(), "extrude-1");
    const auto allowed = [&] { return span(seen(work.model(), size_of("extrude-1", "distance")), "allowed"); };
    work.good(set("extrude-1", "distance", R"("type":"plusMinus","upper":"0.05")"));
    EXPECT_EQ(allowed(), "21.95 to 22.05");
    work.good(set("extrude-1", "distance", R"("type":"deviations","upper":"0.02","lower":"-0.01")"));
    EXPECT_EQ(allowed(), "21.99 to 22.02");
    work.good(set("extrude-1", "distance", R"("type":"limits","upper":"22.05","lower":"21.95")"));
    EXPECT_EQ(allowed(), "21.95 to 22.05");
    EXPECT_NEAR(volume(work.model(), "extrude-1"), before, 1e-9);
    work.good(commands::distance("extrude-1", 30));
    EXPECT_EQ(allowed(), "29.95 to 30.05");
    EXPECT_NEAR(volume(work.model(), "extrude-1") / before, 30.0 / 22.0, 1e-9);
}

// C1: a dimension of a sketch, a setting of a hole and one of another step; C2: a value can be a formula, and follows its parameter.
TEST(tolerance, any_driving_size_takes_one_with_formulas) {
    auto work = bore_and_pin();
    work.good(params_fixtures::add("play", "0.04 mm"));
    work.good(set("sketch-1", "edge", R"("type":"plusMinus","upper":"play / 2")"));
    work.good(set("hole-1", "diameter", R"("type":"deviations","upper":"+0.02","lower":"-play")"));
    const auto edge = [&] { return span(seen(work.model(), size_of("sketch-1", "edge")), "allowed"); };
    EXPECT_EQ(edge(), "21.98 to 22.02");
    EXPECT_EQ(span(seen(work.model(), size_of("hole-1", "diameter")), "allowed"), "21.96 to 22.02");
    const auto play = params_fixtures::id_of(work.document, "play");
    work.good(params_fixtures::rename(play, "slack"));
    EXPECT_EQ(member(*seen(work.model(), size_of("sketch-1", "edge")).member("now"), "upper"), "slack / 2");
    work.good(params_fixtures::edit(play, "0.2 mm"));
    EXPECT_EQ(edge(), "21.9 to 22.1");
    EXPECT_NE(work.run(params_fixtures::remove(play)), "ok");
    work.good(params_fixtures::remove(play, R"({"value":"now"})"));
    EXPECT_EQ(edge(), "21.9 to 22.1");
    EXPECT_NE(work.run(set("sketch-1", "edge", R"("type":"plusMinus","upper":"nothing / 2")")), "ok");
    EXPECT_NE(work.run(set("sketch-1", "missing", R"("type":"plusMinus","upper":"0.1")")), "ok");
}

// C4: what cannot be is refused and changes nothing; the draft of a panel says the same.
TEST(tolerance, an_impossible_one_is_refused) {
    auto work = bore_and_pin();
    work.good(set("sketch-1", "edge", R"("type":"plusMinus","upper":"0.05")"));
    const auto kept = core::write(work.model());
    EXPECT_EQ(work.run(set("sketch-1", "edge", R"("type":"limits","upper":"21.9","lower":"22.1")")), "The larger size goes on top");
    EXPECT_EQ(work.run(set("sketch-1", "edge", R"("type":"deviations","upper":"-0.02","lower":"0.01")")), "The larger size goes on top");
    EXPECT_NE(work.run(set("sketch-1", "edge", R"("type":"plusMinus","upper":"-0.1")")), "ok");
    EXPECT_NE(work.run(set("sketch-1", "edge", R"("type":"deviations","upper":"0","lower":"-23")")), "ok");
    EXPECT_EQ(core::write(work.model()), kept);
    EXPECT_EQ(member(seen(work.model(), size_of("sketch-1", "edge", R"(,"draft":{"type":"limits","upper":"21.9","lower":"22.1"})")), "refused"), "The larger size goes on top");
}

// R-MACH-002 TC-4: what is no size, what only measures and what follows something else takes none, each with its reason.
TEST(tolerance, sizes_that_take_none_say_why) {
    auto work = bore_and_pin();
    const std::string hole = R"({"part":"part-1","face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"through":true,)";
    work.good(make("add_hole", hole + R"("kind":"tapped","size":"M5","positions":[{"x":8,"y":8}]})"));
    work.good(make("add_hole", hole + R"("kind":"simple","size":"custom","fit":"slip","holds":"extrude-2","positions":[{"x":48,"y":14}]})"));
    work.good(make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[9,0]}],)"
                                 R"("constraints":[)" + drawings::size_rule("seen", "length", drawings::ref("line-1"), 9, false) + "]}"));
    work.good(make("add_pattern", R"({"part":"part-1","body":"extrude-1","items":"body","kind":"linear","direction1":[1,0,0],"count1":2,"spacing1":200})"));
    const auto kept = core::write(work.model());
    const auto refused = [&](const std::string &feature, const std::string &field) {
        return work.run(set(feature, field, R"("type":"plusMinus","upper":"0.1")"));
    };
    EXPECT_EQ(refused("pattern-1", "count1"), "This is a number, not a size");
    EXPECT_EQ(refused("hole-2", "diameter"), "The size of a thread has no tolerance here");
    EXPECT_EQ(refused("hole-3", "diameter"), "This hole follows the part that goes in, and its fit is set with the hole");
    EXPECT_EQ(refused("sketch-2", "seen"), "This size only measures. A tolerance belongs to a size that is typed");
    EXPECT_EQ(core::write(work.model()), kept);
}

// It stays through save and open, undo and redo, and a change of units; none leaves no trace.
TEST(tolerance, it_stays_with_the_project) {
    auto work = bore_and_pin();
    const auto text = [&] { return core::write(work.model()); };
    const auto without = text();
    work.good(set("hole-1", "diameter", R"("type":"fit","code":"H7")"));
    work.good(set("sketch-1", "across", R"("type":"limits","upper":"22.05 mm","lower":"21.95")"));
    const auto with = text();
    ASSERT_TRUE(work.document.undo());
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(text(), without);
    ASSERT_TRUE(work.document.redo());
    ASSERT_TRUE(work.document.redo());
    EXPECT_EQ(text(), with);
    const auto opened = core::open_bytes(core::pack(work.model(), nullptr), "fit.hackcad");
    ASSERT_TRUE(std::holds_alternative<core::Project>(opened));
    EXPECT_EQ(core::write(std::get<core::Project>(opened).model), with);

    work.good(make("set_units", R"({"units":"in_decimals"})"));
    const auto bore = seen(work.model(), size_of("hole-1", "diameter"));
    EXPECT_EQ(member(bore, "label"), "Ø0.866 H7");
    EXPECT_EQ(span(bore, "allowed"), "0.8661 to 0.8670");
    work.good(make("set_units", R"({"units":"mm"})"));
    work.good(set("sketch-1", "across", R"("type":"none")"));
    work.good(set("hole-1", "diameter", R"("type":"none")"));
    EXPECT_EQ(text(), without);
}

// A radius said as a diameter has twice the deviations; a diameter with a fit is not said as a radius.
TEST(tolerance, a_radius_and_a_diameter_allow_the_same) {
    auto work = bore_and_pin();
    const auto as = [](const std::string &type) { return make("restate_rule", R"({"feature":"sketch-1","rule":"across","type":")" + type + "\"}"); };
    work.good(set("sketch-1", "across", R"("type":"deviations","upper":"0.02","lower":"-0.01")"));
    work.good(as("radius"));
    EXPECT_EQ(span(seen(work.model(), size_of("sketch-1", "across")), "allowed"), "10.995 to 11.010");
    work.good(as("diameter"));
    EXPECT_EQ(span(seen(work.model(), size_of("sketch-1", "across")), "allowed"), "21.99 to 22.02");
    work.good(set("sketch-1", "across", R"("type":"fit","code":"g6")"));
    EXPECT_EQ(work.run(as("radius")), "A fit belongs to a diameter. Take the fit away first.");
}

// R-MACH-002 TC-3: C6, C7
TEST(tolerance, a_sheet_says_the_tolerances_of_the_model_and_its_own) {
    drawings::Sheet sheet({commands::part("Bar"),
                           drawings::outline({{0, 0}, {22, 0}, {22, 40}, {0, 40}}, drawings::size_rule("wide", "length", drawings::ref("line-1"), 22) + "," +
                                                                                       drawings::size_rule("deep", "length", drawings::ref("line-2"), 40)),
                           make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":10})")});
    sheet.good(set("sketch-1", "wide", R"("type":"plusMinus","upper":"0.05")"));
    const auto plan = drawings::read(sheet.model(), "import_plan", R"({"sheet":"sheet-1"})");
    sheet.good(make("add_dimensions", R"({"sheet":"sheet-1","dimensions":)" + json::write(*plan.member("dimensions")) + "}"));
    const auto label = [&]() -> std::string {
        for (const auto &one : sheet.dimensions())
            for (const auto &source : drawings::array(one, "sources"))
                if (member(source, "size") == "wide")
                    return member(one, "text");
        return "none";
    };
    EXPECT_EQ(label(), "22 ±0.05");
    sheet.good(set("sketch-1", "wide", R"("type":"deviations","upper":"0.02","lower":"-0.005")"));
    EXPECT_EQ(label(), "22 +0.020⁄−0.005");
    sheet.good(set("sketch-1", "wide", R"("type":"limits","upper":"22.05","lower":"21.95")"));
    EXPECT_EQ(label(), "22.05⁄21.95");

    // One made on the sheet: from an edge of the front view, 11 wide on paper at 1:2.
    ASSERT_EQ(sheet.add("front", sheet.line("front", -5.5, -2.5, 5.5, -2.5), 80, 40), "ok");
    EXPECT_EQ(sheet.label(), "22");
    const auto features = [&] {
        std::string all;
        for (const auto &feature : sheet.model().parts.front()->features)
            all += json::write(json::Value{feature->params}) + json::write(json::Value{feature->tolerances});
        return all;
    };
    const auto before = features();
    const auto id = drawings::text(sheet.dimensions().back(), "id");
    const auto own = [&](const std::string &more) { return make("set_sheet_tolerance", R"({"sheet":"sheet-1","dimension":")" + id + "\"," + more + "}"); };
    sheet.good(own(R"("type":"plusMinus","upper":"0.1")"));
    EXPECT_EQ(sheet.label(), "22 ±0.1");
    EXPECT_EQ(features(), before);
    EXPECT_EQ(sheet.run(own(R"("type":"limits","upper":"21.9","lower":"22.1")")), "The larger size goes on top");
    EXPECT_EQ(sheet.label(), "22 ±0.1");
    sheet.good(own(R"("type":"none")"));
    EXPECT_EQ(sheet.label(), "22");
    const auto imported = drawings::text(sheet.dimensions().front(), "id");
    EXPECT_EQ(sheet.run(make("set_sheet_tolerance", R"({"sheet":"sheet-1","dimension":")" + imported + R"(","type":"plusMinus","upper":"0.1"})")),
              "This dimension comes from the model. Give the size in the model its tolerance"); // TC-4, C9
}

// R-MACH-003 C8 on a sheet: the fit of a hole is in its callout.
TEST(tolerance, a_callout_names_the_fit_of_a_hole) {
    auto part = drawings::plate_with_hole();
    part.push_back(set("hole-1", "diameter", R"("type":"fit","code":"H7")"));
    drawings::Sheet sheet(part);
    const auto plan = drawings::read(sheet.model(), "import_plan", R"({"sheet":"sheet-1"})");
    sheet.good(make("add_dimensions", R"({"sheet":"sheet-1","dimensions":)" + json::write(*plan.member("dimensions")) + "}"));
    std::string callout;
    for (const auto &one : sheet.dimensions())
        for (const auto &source : drawings::array(one, "sources"))
            if (member(source, "size") == "hole")
                callout = member(one, "text");
    EXPECT_EQ(callout, "⌀8 H7 THRU");
}

// R-MACH-003 TC-1: C1, C3
TEST(fits, limits_and_gaps_are_those_of_the_standard) {
    using Row = std::pair<long, long>;
    const std::map<double, std::map<std::string, Row>> wanted{{5, {{"H7", {12, 0}}, {"g6", {-4, -12}}, {"h6", {0, -8}}}},
                                                              {8, {{"H7", {15, 0}}, {"g6", {-5, -14}}, {"h6", {0, -9}}}},
                                                              {15, {{"H7", {18, 0}}, {"g6", {-6, -17}}, {"h6", {0, -11}}}},
                                                              {22, {{"H7", {21, 0}}, {"g6", {-7, -20}}, {"h6", {0, -13}}}},
                                                              {40, {{"H7", {25, 0}}, {"g6", {-9, -25}}, {"h6", {0, -16}}}}};
    for (const auto &[size, codes] : wanted)
        for (const auto &[code, row] : codes)
            EXPECT_EQ(microns(code, size), row) << code << " at " << size;
    auto work = bore_and_pin();
    const auto pair = [&](const std::string &shaft) { return seen(work.model(), size_of("hole-1", "diameter", R"(,"draft":{"type":"fit","code":"H7"},"hole":"H7","shaft":")" + shaft + "\"")); };
    const auto sliding = pair("g6");
    EXPECT_EQ(span(sliding, "allowed"), "22.000 to 22.021");
    EXPECT_EQ(span(sliding, "gap"), "0.007 to 0.041");
    EXPECT_EQ(span(pair("h6"), "gap"), "0.000 to 0.034");
    work.good(set("sketch-1", "across", R"("type":"fit","code":"g6")"));
    EXPECT_EQ(span(seen(work.model(), size_of("sketch-1", "across")), "allowed"), "21.980 to 21.993");
}

// R-MACH-003 TC-2: C2, C7
TEST(fits, the_borders_of_the_ranges_and_what_is_not_covered) {
    EXPECT_EQ(microns("H7", 18).first, 18);
    EXPECT_EQ(microns("H7", 18.001).first, 21);
    EXPECT_EQ(microns("H7", 30).first, 21);
    EXPECT_EQ(microns("H7", 120).first, 35);
    for (const double size : {120.5, 0.0, -5.0, std::nan("")})
        EXPECT_NE(refusal("H7", size).find("Fits cover sizes above 0 and up to 120 mm"), std::string::npos) << size;
    const auto unknown = refusal("H6", 22);
    EXPECT_NE(unknown.find("H7, H8, H9 and H11"), std::string::npos) << unknown;
}

// A size worked out from inches can miss a border by less than a computer keeps; it belongs to the range of the border.
TEST(fits, a_border_is_met_with_the_rounding_of_a_computer) {
    EXPECT_EQ(microns("H7", 18 / 25.4 * 25.4 + 1e-12).first, 18);
    EXPECT_EQ(refusal("H7", 120 + 1e-12), "none");
}

// Every zone is as wide as its grade in every range: a slip of one digit in the data file shows here.
TEST(fits, zones_of_a_grade_are_equally_wide) {
    const auto &table = core::tolerance::fit_table();
    ASSERT_EQ(table.zones.size(), 13U);
    std::map<std::string, std::vector<long>> grades;
    for (const auto &zone : table.zones) {
        ASSERT_EQ(zone.ranges.size(), table.up_to.size()) << zone.code;
        std::vector<long> widths;
        for (const auto &one : zone.ranges)
            widths.push_back(std::lround((one.upper - one.lower) * 1000));
        const auto grade = zone.code.substr(1);
        const auto [there, added] = grades.emplace(grade, widths);
        EXPECT_EQ(there->second, widths) << zone.code;
        for (std::size_t i = 1; i < widths.size(); ++i)
            EXPECT_GE(widths[i], widths[i - 1]) << zone.code;
    }
    EXPECT_EQ(grades.size(), 5U); // 6, 7, 8, 9 and 11
    for (std::size_t i = 1; i < table.over.size(); ++i)
        EXPECT_EQ(table.over[i], table.up_to[i - 1]);
}

// R-MACH-003 TC-3: C4
TEST(fits, an_inch_size_shows_limits_in_inches) {
    Work work;
    work.good(make("set_units", R"({"units":"in_decimals"})"));
    for (const auto &command : {commands::part("Plate"), commands::extrude("part-1", 60, 40, 10),
                                make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":"7/8 in","through":true,"face":)" + TOP + R"(,"positions":[{"x":30,"y":20}]})"),
                                set("hole-1", "diameter", R"("type":"fit","code":"H7")")})
        work.good(command);
    EXPECT_EQ(span(seen(work.model(), size_of("hole-1", "diameter")), "allowed"), "0.8750 to 0.8758");
}

// C5: the pairs by what they are for; C6: which codes a size takes.
TEST(fits, pairs_by_purpose_and_codes_by_side) {
    auto work = bore_and_pin();
    std::vector<std::string> pairs;
    const auto view = seen(work.model(), size_of("hole-1", "diameter"));
    for (const auto &one : drawings::array(view, "fits")) {
        pairs.push_back(member(one, "name") + " " + member(one, "hole") + "/" + member(one, "shaft"));
        EXPECT_FALSE(member(one, "use").empty());
    }
    EXPECT_EQ(pairs, (std::vector<std::string>{"Loose running H11/c11", "Free running H9/d9", "Running H8/f7", "Sliding H7/g6", "Locating H7/h6", "Locating, light tap H7/k6",
                                               "Locating, tight H7/n6", "Press H7/p6", "Heavy press H7/s6"}));
    EXPECT_EQ(work.run(set("hole-1", "diameter", R"("type":"fit","code":"g6")")), "g6 is for shafts. A hole takes a code with a capital letter");
    EXPECT_NE(work.run(set("sketch-1", "across", R"("type":"fit","code":"H6")")).find("H7, H8, H9 and H11"), std::string::npos);
    EXPECT_EQ(work.run(set("sketch-1", "edge", R"("type":"fit","code":"g6")")), "Fits are for holes and shafts");
    EXPECT_EQ(work.run(set("extrude-1", "distance", R"("type":"fit","code":"H7")")), "Fits are for holes and shafts");
}

// UXR-MACH-001 C2: values typed over those of a fit keep its code and what the standard has. A size that leaves the table keeps the code.
TEST(fits, own_values_and_sizes_that_leave_the_table) {
    auto work = bore_and_pin();
    work.good(set("hole-1", "diameter", R"("type":"deviations","upper":"0.03","lower":"0","code":"H7")"));
    auto view = seen(work.model(), size_of("hole-1", "diameter"));
    EXPECT_EQ(member(*view.member("standard"), "code"), "H7");
    EXPECT_EQ(member(*view.member("standard"), "upper"), "+0.021");
    EXPECT_EQ(member(view, "label").find("H7"), std::string::npos);
    work.good(set("sketch-1", "across", R"("type":"fit","code":"g6")"));
    work.good(make("change_rule", R"({"feature":"sketch-1","rule":"across","value":130})"));
    view = seen(work.model(), size_of("sketch-1", "across"));
    EXPECT_NE(member(view, "problem").find("Fits cover sizes above 0 and up to 120 mm"), std::string::npos) << json::write(view);
    EXPECT_EQ(member(view, "label"), "Ø130 g6");
    EXPECT_EQ(work.run(set("sketch-1", "across", R"("type":"fit","code":"h6")")), "Fits cover sizes above 0 and up to 120 mm");
}

/** The row of a size in the list of a part, which must fit the schema. */
json::Value row_of(const core::Model &model, const std::string &part, const std::string &feature, const std::string &field) {
    const auto list = drawings::read(model, "tolerance_sizes", R"({"part":")" + part + "\"}");
    for (const auto &one : drawings::array(list, "sizes"))
        if (member(one, "feature") == feature && member(one, "field") == field)
            return one;
    ADD_FAILURE() << "no " << feature << " " << field << " in " << json::write(list);
    return {json::Object{}};
}

// The list of a part knows the round faces of a hole and of a shaft, so that a click on one finds its size.
TEST(tolerance, the_sizes_of_a_part_know_their_round_faces) {
    auto work = bore_and_pin();
    work.good(set("hole-1", "diameter", R"("type":"fit","code":"H7")"));
    const auto bore = row_of(work.model(), "part-1", "hole-1", "diameter");
    EXPECT_EQ(member(bore, "side"), "hole");
    EXPECT_EQ(member(bore, "label"), "Ø22 H7");
    EXPECT_EQ(drawings::array(bore, "faces").size(), 1U);
    EXPECT_NEAR(*drawings::array(bore, "at")[2].as<double>(), 22, 1e-6); // its label stands where the hole opens to who looks from above
    const auto pin = row_of(work.model(), "part-2", "sketch-1", "across");
    EXPECT_EQ(member(pin, "side"), "shaft");
    EXPECT_EQ(drawings::array(pin, "faces").size(), 1U);
    EXPECT_TRUE(drawings::array(row_of(work.model(), "part-2", "sketch-1", "edge"), "faces").empty());
}

// A turned diameter is one across a shaft too.
TEST(tolerance, a_turned_diameter_is_a_shaft) {
    turning_work::Lathe lathe;
    lathe.start();
    lathe.draw(turning_work::LEG, turning_work::STATIONS);
    params_fixtures::run(lathe, turning_work::command("add_turning", {{"sketch", {std::string("sketch-1")}}, {"square", {std::string("5")}}}));
    const auto model = *lathe.document().snapshot();
    const auto list = drawings::read(model, "tolerance_sizes", R"({"part":")" + model.parts.front()->id + "\"}");
    int across = 0;
    for (const auto &one : drawings::array(list, "sizes"))
        if (member(one, "feature") == "sketch-1") {
            ++across;
            EXPECT_TRUE(*one.member("across")->as<bool>()) << json::write(one);
            EXPECT_EQ(member(one, "label").rfind("Ø", 0), 0U) << json::write(one);
        }
    EXPECT_EQ(across, 5);
}

} // namespace
