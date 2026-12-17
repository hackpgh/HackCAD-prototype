// How lengths are shown and typed (R-APP-009, R-APP-010).
#include "core/units.h"

#include "core/document.h"

#include <bit>
#include <clocale>
#include <cmath>

#include <gtest/gtest.h>

#include "commands.h"

namespace {

using core::Display;
using core::Units;

constexpr Display MM{Units::mm}, FRACTIONS{Units::inch_fractions}, DECIMALS{Units::inch_decimals}, MACHINING{Units::mm, true};

std::string shown(double length, const Display &display) {
    const auto result = core::show_length(length, display);
    return result.text + (result.rounded ? " (rounded)" : "");
}

double read_text(const std::string &text, Units units) {
    const auto result = core::read_length(text, units);
    if (const auto *problem = std::get_if<core::NotALength>(&result)) {
        ADD_FAILURE() << text << ": " << problem->reason;
        return NAN;
    }
    return std::get<double>(result);
}

core::NotALength refused(const std::string &text, Units units = Units::inch_fractions) {
    const auto result = core::read_length(text, units);
    if (const auto *length = std::get_if<double>(&result)) {
        ADD_FAILURE() << text << " was read as " << *length;
        return {};
    }
    return std::get<core::NotALength>(result);
}

} // namespace

// R-APP-009 TC-1
TEST(units, lengths_as_text) {
    const struct {
        double length;
        const char *fractions, *decimals, *mm, *machining;
    } cases[] = {
        {34.925, "1 3/8", "1.375", "34.93 (rounded)", "34.925"},
        {18.25625, "23/32", "0.719 (rounded)", "18.26 (rounded)", "18.256 (rounded)"},
        {25, "31/32 (rounded)", "0.984 (rounded)", "25", "25"},
        {12.7, "1/2", "0.500", "12.7", "12.7"},
        {10.126, "13/32 (rounded)", "0.399 (rounded)", "10.13 (rounded)", "10.126"},
        {0, "0", "0.000", "0", "0"},
        {25.4, "1", "1.000", "25.4", "25.4"},
        {0.1, "0 (rounded)", "0.004 (rounded)", "0.1", "0.1"},
        {1.005, "1/32 (rounded)", "0.040 (rounded)", "1.01 (rounded)", "1.005"},
        {25.39, "1 (rounded)", "1.000 (rounded)", "25.39", "25.39"},
        {-34.925, "-1 3/8", "-1.375", "-34.93 (rounded)", "-34.925"},
        {-0.001, "0 (rounded)", "0.000 (rounded)", "0 (rounded)", "-0.001"},
        {1e6, "39370 3/32 (rounded)", "39370.079 (rounded)", "1000000", "1000000"},
        {0.1 + 0.2, "0 (rounded)", "0.012 (rounded)", "0.3", "0.3"}, // not marked for the last bit of a number
    };
    for (const auto &c : cases) {
        EXPECT_EQ(shown(c.length, FRACTIONS), c.fractions) << c.length;
        EXPECT_EQ(shown(c.length, DECIMALS), c.decimals) << c.length;
        EXPECT_EQ(shown(c.length, MM), c.mm) << c.length;
        EXPECT_EQ(shown(c.length, MACHINING), c.machining) << c.length;
    }
    EXPECT_EQ(shown(NAN, MM), "? (rounded)");
    EXPECT_EQ(shown(1e300, FRACTIONS), "? (rounded)");
}

// R-APP-009 C5
TEST(units, the_other_system) {
    EXPECT_EQ(core::show_in_other_units(25, FRACTIONS), "25 mm");
    EXPECT_EQ(core::show_in_other_units(18.25625, DECIMALS), "18.25625 mm");
    EXPECT_EQ(core::show_in_other_units(34.925, MACHINING), "1.375 in");
    EXPECT_EQ(core::show_in_other_units(25, MM), "\xE2\x89\x88 31/32 in");
    EXPECT_EQ(core::show_in_other_units(10.126, MM), "10.126 mm \xC2\xB7 \xE2\x89\x88 13/32 in");
    EXPECT_EQ(core::show_in_other_units(12.7, MACHINING), "0.500 in");
    EXPECT_EQ(core::show_in_other_units(100.0 / 3, FRACTIONS), "\xE2\x89\x88 33.333333 mm");
}

TEST(units, precision) {
    EXPECT_EQ(core::precision(MM), "0.01");
    EXPECT_EQ(core::precision(MACHINING), "0.001");
    EXPECT_EQ(core::precision(FRACTIONS), "1/32");
    EXPECT_EQ(core::precision(DECIMALS), "0.001");
    for (const auto units : {Units::mm, Units::inch_fractions, Units::inch_decimals})
        EXPECT_EQ(core::units_named(core::name_of(units)), units);
    EXPECT_FALSE(core::units_named("in"));
}

// R-APP-009 TC-2
TEST(units, switching_never_changes_a_length) {
    core::Model start;
    start.units = Units::inch_fractions;
    core::Document document(start);
    const auto execute = [&](const std::string &command) {
        ASSERT_TRUE(std::holds_alternative<std::uint64_t>(document.execute(command))) << command;
    };
    execute(commands::part("Box"));
    execute(R"({"schema":1,"id":"x","type":"add_extrude","args":{"part":"part-1","width":25,"depth":18.25625,"distance":0.1}})");
    const auto text = core::write(*document.snapshot());
    const auto width = [&] { return *document.snapshot()->parts[0]->features[0]->params.at("width").as<double>(); };
    for (const auto *units : {"mm", "in_decimals", "in_fractions"}) {
        document.clear_events();
        execute(commands::make("set_units", std::string(R"({"units":")") + units + "\"}"));
        EXPECT_EQ(core::name_of(document.snapshot()->units), units);
        EXPECT_EQ(std::bit_cast<std::uint64_t>(width()), std::bit_cast<std::uint64_t>(25.0));
        EXPECT_EQ(core::write(*document.snapshot()), text);
        ASSERT_EQ(document.events().size(), 1u);
        EXPECT_EQ(json::write(*document.events()[0].member("changed")), R"([{"id":"units","kind":"setting"}])");
    }
    // Every choice is a step that undo takes back (C6).
    EXPECT_EQ(document.next_step(true)->name, "Units");
    for (const auto units : {Units::inch_decimals, Units::mm, Units::inch_fractions}) {
        ASSERT_TRUE(document.undo());
        EXPECT_EQ(document.snapshot()->units, units);
    }
}

// R-APP-010 TC-1
TEST(units, typed_lengths) {
    const std::pair<const char *, double> inches[] = {
        {"25mm", 25}, {"25 MM", 25}, {"2.5cm", 25}, {"0.025 m", 25}, {"0.75\"", 19.05}, {"3/4", 19.05},
        {"1 3/8in", 34.925}, {"1-3/8", 34.925}, {"1'", 304.8}, {"2", 50.8}, {"0,75in", 19.05},
        {" 1 3/8 \" ", 34.925}, {"1 ft", 304.8}, {"-1/2", -12.7}, {"+2", 50.8}, {".5", 12.7}, {"5.", 127},
        {"0", 0}, {"1\xC2\xA0" "3/8\xE2\x80\xB3", 34.925}, {"\xE2\x88\x92" "1", -25.4}, {"1 1/2 mm", 1.5},
    };
    for (const auto &[text, expected] : inches) {
        EXPECT_NEAR(read_text(text, Units::inch_fractions), expected, 1e-9) << text;
        EXPECT_NEAR(read_text(text, Units::inch_decimals), expected, 1e-9) << text;
    }
    EXPECT_EQ(read_text("2", Units::mm), 2);
    EXPECT_EQ(read_text("0.1", Units::mm), 0.1);
    EXPECT_EQ(read_text("3/4\"", Units::mm), 19.05);
}

// R-APP-010 TC-2, without the field
TEST(units, what_is_no_length) {
    for (const auto *text : {"1 - 3/8", "1 + 2", "2*3", "(1)", "=depth", "10 mm / 2", "1/2 + 1", "2^2"}) {
        const auto refusal = refused(text);
        EXPECT_TRUE(refusal.expression) << text;
        EXPECT_NE(refusal.reason.find(std::string("`") + text + "`"), std::string::npos) << refusal.reason;
    }
    const std::pair<const char *, const char *> cases[] = {
        {"12 furlongs", "`furlongs` is not a unit"}, {"1.234,5", "`1.234,5`"}, {"1,234,567", "`1,234,567`"},
        {"3/0", "`3/0`"}, {"1 3/0 in", "`3/0`"}, {"", "nothing typed"}, {"   ", "nothing typed"}, {"depth", "`depth`"},
        {".", "`.`"}, {"-", "can't be read"}, {"1 2", "`2`"}, {"5 mm 3", "`3`"}, {"1 3/8/2", "expression"},
        {"2 km", "`km` is not a unit"}, {"1.5 3/8", "`3/8`"}, {"1e3", "`e3`"}, {"2000000 m", "longer than"},
        {"\xC3\xA4", "\xC3\xA4"},
    };
    for (const auto &[text, named] : cases)
        EXPECT_NE(refused(text).reason.find(named), std::string::npos) << text << ": " << refused(text).reason;
}

// R-APP-010 V1
TEST(units, an_exact_text_gives_the_same_length_again) {
    for (const auto &display : {MM, MACHINING, FRACTIONS, DECIMALS})
        for (int i = 0; i < 20000; ++i) {
            const double length = display.units == Units::inch_fractions ? i * 25.4 / 32 : i * 0.0254;
            const auto text = core::show_length(length, display);
            if (text.rounded)
                continue;
            ASSERT_NEAR(read_text(text.text, display.units), length, 1e-9) << text.text;
        }
}
