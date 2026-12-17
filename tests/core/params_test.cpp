// Formulas: names, arithmetic, inch forms, units, kinds and mistakes (R-PRM-001, R-PRM-002).
#include "core/context.h"
#include "core/disk.h"
#include "core/params/parameters.h"
#include "core/params/views.h"

#include <gtest/gtest.h>

#include "params_fixtures.h"
#include "temporary.h"

using namespace params_fixtures;
namespace params = core::params;
using params::Kind;

namespace {

params::Result nothing_named(std::string_view formula, core::Units units = core::Units::mm) {
    return params::evaluate(formula, units, [](std::string_view) { return std::nullopt; });
}

// A formula as a field of a kind takes it, in the units of the document.
params::Result in_field(const core::Document &document, const std::string &formula, Kind kind) {
    const auto model = document.snapshot();
    const bool mm = model->units == core::Units::mm;
    return params::field_value(params::Names(*model), params::PROJECT, {json::Object{{"formula", {formula}}, {"typed", {std::string(mm ? "mm" : "in")}}}}, kind);
}

double number(const params::Result &result) {
    if (const auto *problem = std::get_if<params::Problem>(&result)) {
        ADD_FAILURE() << problem->reason << " at " << problem->position;
        return 0;
    }
    return std::get<params::Quantity>(result).value;
}

std::string reason(const params::Result &result) {
    const auto *problem = std::get_if<params::Problem>(&result);
    return problem ? problem->reason : "";
}

std::size_t position(const params::Result &result) {
    const auto *problem = std::get_if<params::Problem>(&result);
    return problem ? problem->position : 0;
}

} // namespace

// R-PRM-001 TC-1
TEST(params, arithmetic_gives_the_same_everywhere) {
    core::Document document;
    for (const auto &[name, formula, kind] : std::vector<std::array<std::string, 3>>{{"travel", "500", "length"},
                                                                                    {"grid", "42", "length"},
                                                                                    {"units_x", "2", "number"},
                                                                                    {"unit_h", "7", "length"},
                                                                                    {"units_h", "3", "number"},
                                                                                    {"r_bend", "3", "length"},
                                                                                    {"t", "4", "length"}})
        run(document, add(name, formula, kind));
    const std::vector<std::pair<std::string, double>> formulas{{"travel + 100", 600},
                                                               {"units_x * grid - 0.5", 83.5},
                                                               {"units_h * unit_h - 2", 19},
                                                               {"r_bend + t", 7},
                                                               {"2 + 3 * 4", 14},
                                                               {"12 / 3 / 2", 2},
                                                               {"-(2 - 5)", 3}};
    for (std::size_t i = 0; i < formulas.size(); ++i) {
        const auto name = "f" + std::to_string(i);
        run(document, add(name, formulas[i].first));
        EXPECT_NEAR(value(document, name), formulas[i].second, 1e-9) << formulas[i].first;
        EXPECT_EQ(named(document, name).formula, formulas[i].first);
    }
}

// R-PRM-001 TC-2
TEST(params, names_are_checked) {
    core::Document document;
    run(document, add("wall", "2", "length"));
    run(document, add("boss_h", "8", "length"));
    run(document, add("r2", "4", "length"));
    const auto before = document.revision();
    std::set<std::string> reasons;
    for (const auto &name : {std::string("2wide"), std::string("top-h"), std::string("mm"), std::string("yes"), std::string("Wall"),
                             std::string(65, 'a')}) {
        const auto said = refusal(document, add(name, "1"));
        EXPECT_FALSE(said.empty()) << name;
        reasons.insert(said);
    }
    EXPECT_GE(reasons.size(), 5u) << "each says what is wrong with it";
    for (const auto *name : {"no", "cm", "m", "in", "ft", "mil", "deg", "a b", "\xC3\xA4"})
        EXPECT_FALSE(refusal(document, add(name, "1")).empty()) << name;
    EXPECT_EQ(document.revision(), before);
    run(document, add(std::string(64, 'a'), "1"));
}

// R-PRM-001 TC-3
TEST(params, inch_fractions_as_they_are_written) {
    core::Document document;
    run(document, commands::make("set_units", R"({"units":"in_fractions"})"));
    run(document, add("a", "3", "length"));
    for (const auto &[formula, inches] : std::vector<std::pair<std::string, double>>{
             {"1 3/8", 1.375}, {"1-3/8", 1.375}, {"3/4", 0.75}, {"2 1/2", 2.5}, {"a - 3/8", 2.625}, {"= 1-3/8\"", 1.375}})
        EXPECT_NEAR(number(in_field(document, formula, Kind::length)), inches * 25.4, 1e-9) << formula;
    // A fraction with a unit after it is a number of that unit, also in a project of millimetres (R-FEAT-002 TC-5).
    run(document, commands::make("set_units", R"({"units":"mm"})"));
    for (const auto &[formula, millimetres] : std::vector<std::pair<std::string, double>>{
             {"1/2 in + 2mm", 14.7}, {"-3/8 in", -9.525}, {"1 1/2 in", 38.1}, {"3/4\"", 19.05}, {"6/4", 1.5}})
        EXPECT_NEAR(number(in_field(document, formula, Kind::length)), millimetres, 1e-9) << formula;
    EXPECT_FALSE(reason(in_field(document, "3 / 2 in", Kind::length)).empty()) << "with spaces it divides by a length";
}

// R-PRM-001 TC-4
TEST(params, mistakes_say_where_they_are) {
    core::Document document;
    run(document, add("wall", "2", "length"));
    const auto wall = id_of(document, "wall");
    EXPECT_FALSE(refusal(document, edit(wall, "2 * * 3")).empty());
    EXPECT_EQ(position(nothing_named("2 * * 3")), 5u);
    EXPECT_EQ(refusal(document, edit(wall, "4 / 0")), "This divides by zero");
    EXPECT_EQ(value(document, "wall"), 2);
    EXPECT_EQ(named(document, "wall").formula, "2");
    EXPECT_FALSE(document.snapshot()->parameters.empty());
    // Others, by the place of the first character at fault.
    for (const auto &[formula, place] : std::vector<std::pair<std::string, std::size_t>>{
             {"(2 + 3", 7}, {"2 + 3)", 6}, {"2 + wide", 5}, {"2 ^ 3", 3}, {"2 + 3 qq", 7}, {"\xC3\xA4 + 1", 1}})
        EXPECT_EQ(position(nothing_named(formula)), place) << formula << ": " << reason(nothing_named(formula));
    for (const auto *formula : {"", " ", "=", "2 +", "1e400", "* 2", "()"})
        EXPECT_FALSE(reason(nothing_named(formula)).empty()) << formula;
}

// R-PRM-001 TC-5
TEST(params, sets_are_kept_in_the_file) {
    const Temporary temporary;
    const auto path = temporary.path("bin.hcad");
    core::Session session({}, "", {temporary.path("recovery")});
    for (const auto &[name, formula, kind, group] :
         std::vector<std::array<std::string, 4>>{{"grid", "42", "length", "System"},
                                                 {"unit_h", "7", "length", "System"},
                                                 {"units_x", "2", "number", "Bin"},
                                                 {"units_y", "1", "number", "Bin"},
                                                 {"units_h", "3", "number", "Bin"},
                                                 {"wall", "1.2", "length", "Bin"},
                                                 {"dividers", "1", "number", "Bin"},
                                                 {"magnets", "yes", "yes_no", "Bin"},
                                                 {"plate_x", "3", "number", "Bin"},
                                                 {"plate_y", "2", "number", "Bin"}}) {
        const auto done = session.execute(add(name, formula, kind, group));
        ASSERT_FALSE(std::get_if<core::Refusal>(&done)) << name;
    }
    const auto refused = session.save(path);
    ASSERT_FALSE(refused) << refused->reason;
    const auto opened = core::Session::open(path, {}, {temporary.path("recovery2")});
    const auto *again = std::get_if<std::unique_ptr<core::Session>>(&opened);
    ASSERT_TRUE(again);
    const auto &before = session.document().snapshot()->parameters;
    const auto &after = (*again)->document().snapshot()->parameters;
    ASSERT_EQ(after.size(), 10u);
    for (std::size_t i = 0; i < 10; ++i) {
        EXPECT_EQ(after[i]->name, before[i]->name);
        EXPECT_EQ(after[i]->group, i < 2 ? "System" : "Bin");
        EXPECT_EQ(after[i]->formula, before[i]->formula);
        EXPECT_EQ(number(after[i]->value), number(before[i]->value));
    }
    EXPECT_EQ(after[7]->name, "magnets");
    EXPECT_EQ(after[7]->kind, Kind::yes_no);
    ASSERT_TRUE(session.undo());
    EXPECT_EQ(session.document().snapshot()->parameters.size(), 9u);
}

// R-PRM-002 TC-1
TEST(params, units_mix_freely) {
    for (const bool inches : {false, true}) {
        core::Document document;
        if (inches)
            run(document, commands::make("set_units", R"({"units":"in_fractions"})"));
        for (const auto &[formula, mm] : std::vector<std::pair<std::string, double>>{{"3 in + 5 mm", 81.2},
                                                                                     {"25mm", 25},
                                                                                     {"0.75\"", 19.05},
                                                                                     {"1'", 304.8},
                                                                                     {"10 mil", 0.254},
                                                                                     {"2 + 5 mm", inches ? 55.8 : 7},
                                                                                     {"2 cm", 20},
                                                                                     {"1 m", 1000},
                                                                                     {"1 ft", 304.8}})
            EXPECT_NEAR(number(in_field(document, formula, Kind::length)), mm, 1e-9) << formula << (inches ? " in inches" : " in mm");
    }
}

// R-PRM-002 TC-2
TEST(params, kinds_are_kept_apart) {
    core::Document document;
    run(document, add("wall", "2 mm", "length"));
    run(document, add("tilt", "15 deg", "angle"));
    const auto kind = [](const params::Result &result) { return std::get<params::Quantity>(result).kind; };
    const auto model = document.snapshot();
    const auto names = params::lookup(*model);
    const auto triple = params::evaluate("wall * 3", core::Units::mm, names);
    EXPECT_NEAR(number(triple), 6, 1e-9);
    EXPECT_EQ(kind(triple), Kind::length);
    const auto ratio = params::evaluate("100 mm / wall", core::Units::mm, names);
    EXPECT_NEAR(number(ratio), 50, 1e-9);
    EXPECT_EQ(kind(ratio), Kind::number);
    const auto turned = in_field(document, "90 + tilt", Kind::angle);
    EXPECT_NEAR(number(turned), 105, 1e-9);
    EXPECT_EQ(kind(turned), Kind::angle);
    EXPECT_EQ(reason(in_field(document, "tilt", Kind::length)), "This needs a length, but the formula gives an angle");
    EXPECT_EQ(reason(in_field(document, "wall", Kind::number)), "This needs a plain number, but the formula gives a length");
    EXPECT_FALSE(reason(params::evaluate("wall + tilt", core::Units::mm, names)).empty());
    EXPECT_FALSE(reason(params::evaluate("wall * wall", core::Units::mm, names)).empty());
}

// R-PRM-002 C5, C6
TEST(params, other_units_change_nothing_but_what_is_shown) {
    core::Document document;
    run(document, add("wall", "2", "length"));
    run(document, add("travel", "500", "length"));
    run(document, add("rail_len", "travel + 100", "length"));
    run(document, add("gap", "3"));
    run(document, add("twice", "gap * 2"));
    run(document, commands::make("set_units", R"({"units":"in_fractions"})"));
    const auto model = document.snapshot();
    EXPECT_NEAR(value(document, "wall"), 2, 1e-9);
    EXPECT_NEAR(value(document, "rail_len"), 600, 1e-9);
    EXPECT_EQ(params::shown_formula(*model, named(document, "wall")), "2 mm");
    EXPECT_EQ(named(document, "wall").formula, "2");
    EXPECT_EQ(params::shown_formula(*model, named(document, "rail_len")), "travel + 100 mm");
    EXPECT_EQ(params::shown_formula(*model, named(document, "gap")), "3") << "a number has no unit";
}

// R-PRM-002 C5
TEST(params, a_number_used_as_a_length_becomes_one) {
    core::Document document;
    run(document, commands::make("set_units", R"({"units":"in_fractions"})"));
    run(document, add("gap", "3"));
    run(document, commands::part("Box"));
    run(document, extrude("part-1", "20 mm", "20 mm", "gap"));
    EXPECT_EQ(named(document, "gap").kind, Kind::length);
    EXPECT_NEAR(value(document, "gap"), 76.2, 1e-9);
    EXPECT_NEAR(setting(document, "extrude-1", "distance"), 76.2, 1e-9);
    // One that another formula needs as a number stays one, and the setting is the same length.
    run(document, add("teeth", "2"));
    run(document, add("pairs", "teeth * 2", "number"));
    run(document, extrude("part-1", "20 mm", "20 mm", "teeth"));
    EXPECT_EQ(named(document, "teeth").kind, Kind::number);
    EXPECT_NEAR(setting(document, "extrude-2", "distance"), 50.8, 1e-9);
    run(document, commands::make("set_units", R"({"units":"mm"})"));
    EXPECT_NEAR(setting(document, "extrude-2", "distance"), 50.8, 1e-9);
}

// The views that shells read (R-PRM-002 C7, R-PRM-003 C7).
TEST(params, views_say_what_a_field_shows) {
    core::Session session;
    for (const auto &command : {add("wall", "2", "length"), add("inner", "40 - 2 * wall", "length"), add("r_corner", "12", "length")}) {
        const auto done = session.execute(command);
        ASSERT_FALSE(std::get_if<core::Refusal>(&done)) << command;
    }
    const auto all = params::read_parameters(session, {json::Object{}});
    const auto &list = *all.member("parameters")->as<json::Array>();
    ASSERT_EQ(list.size(), 3u);
    EXPECT_EQ(list[0].member("uses")->as<json::Array>()->size(), 1u);
    const auto said = [&](const char *formula, const char *more, const char *member) {
        const auto args = json::parse(std::string(R"({"formula":")") + formula + "\"" + more + "}");
        const auto result = params::read_expression(session, *args);
        const auto *found = result.member(member);
        return found && found->as<std::string>() ? *found->as<std::string>() : std::string("none in ") + json::write(result);
    };
    EXPECT_EQ(said("inner + 1", R"(,"kind":"length")", "shown"), "37 mm");
    EXPECT_EQ(said("r_corner", R"(,"kind":"length")", "other"), "\xE2\x89\x88 0.472 in");
    EXPECT_EQ(said("19.05", R"(,"kind":"length")", "other"), "0.75 in");
    EXPECT_EQ(said("inner", R"(,"kind":"length","parameter":"parameter-1")", "reason"),
              "This goes round in a circle: wall \xE2\x86\x92 inner \xE2\x86\x92 wall");
    EXPECT_EQ(said("15 deg", "", "shown"), "15\xC2\xB0");
}
