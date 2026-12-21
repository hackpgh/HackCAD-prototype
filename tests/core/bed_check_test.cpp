// The check of the printer bed (R-PRT-003).
#include "core/print/bed_check.h"

#include "core/printers.h"
#include "core/schema.h"
#include "core/session.h"

#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"

namespace {

using core::print::Size;

// What the check says of a box on the MK4, as in the table of TC-1.
std::string said(const Size &box) {
    const auto fit = core::print::check_bed(box, {.x = 250, .y = 210, .z = 220});
    std::string result = fit.fits ? "fits" : "does not fit";
    if (fit.turned)
        result += " turned";
    for (const auto &over : fit.over)
        result += std::string("; ") + over.axis + " over by " + json::write(json::Value{over.by});
    if (fit.fits_if_turned)
        result += "; fits if turned";
    return result;
}

json::Value check(const core::Session &session) {
    const json::Value args{json::Object{}};
    EXPECT_EQ(schema::check(args, *schema::definition("query:bed_check")).value_or(""), "");
    auto result = core::print::read_bed_check(session, args);
    EXPECT_EQ(schema::check(result, *schema::definition("view:bed_check")).value_or(""), "") << json::write(result);
    return result;
}

void run(core::Session &session, const std::string &command) {
    ASSERT_TRUE(std::holds_alternative<std::uint64_t>(session.execute(command))) << command;
}

} // namespace

// R-PRT-003 TC-1
TEST(bed_check, limits_of_the_mk4) {
    EXPECT_EQ(said({.x = 126, .y = 84, .z = 5}), "fits");
    EXPECT_EQ(said({.x = 250, .y = 210, .z = 220}), "fits");
    EXPECT_EQ(said({.x = 250.01, .y = 210.01, .z = 220.01}), "fits") << "0.01 of rounding";
    EXPECT_EQ(said({.x = 250.02, .y = 84, .z = 5}), "does not fit; x over by 0.02") << "and no more";
    EXPECT_EQ(said({.x = 210, .y = 250, .z = 10}), "fits turned");
    EXPECT_EQ(said({.x = 294, .y = 84, .z = 5}), "does not fit; x over by 44");
    EXPECT_EQ(said({.x = 100, .y = 100, .z = 240}), "does not fit; z over by 20; fits if turned");
    EXPECT_EQ(said({.x = 260, .y = 260, .z = 260}), "does not fit; x over by 10; y over by 50; z over by 40");
    EXPECT_EQ(said({.x = 300, .y = 100, .z = 5}), "does not fit; x over by 50") << "the diagonal does not count";
}

// R-PRT-003 TC-3
TEST(bed_check, no_printer) {
    core::Session session;
    run(session, commands::part("Plate"));
    run(session, commands::extrude("part-1", 294, 84, 5));
    const auto result = check(session);
    EXPECT_EQ(*result.member("message")->as<std::string>(), "Pick a printer to check the bed");
    EXPECT_TRUE(result.member("bodies")->as<json::Array>()->empty());
    EXPECT_EQ(result.member("printer"), nullptr);
}

// R-PRT-003 C1, C2, C4: every body of the project, with the printer it has now.
TEST(bed_check, the_bodies_of_the_project) {
    core::Session session;
    run(session, commands::part("Plate"));
    run(session, commands::extrude("part-1", 294, 84, 5));
    const auto &mk4 = *core::find_printer(core::builtin_printers(), "prusa-mk4");
    run(session, commands::make("set_printer", json::write(json::Value{json::Object{{"printer", core::source_json(mk4)}}})));
    auto result = check(session);
    EXPECT_EQ(result.member("message"), nullptr);
    EXPECT_EQ(*result.member("printer")->member("name")->as<std::string>(), "Prusa MK4");
    EXPECT_DOUBLE_EQ(*result.member("printer")->member("buildVolume")->member("y")->as<double>(), 210);
    auto bodies = *result.member("bodies")->as<json::Array>();
    ASSERT_EQ(bodies.size(), 1u);
    EXPECT_EQ(*bodies[0].member("id")->as<std::string>(), "extrude-1");
    EXPECT_EQ(*bodies[0].member("name")->as<std::string>(), "Plate");
    EXPECT_FALSE(*bodies[0].member("fits")->as<bool>());
    const auto &over = *bodies[0].member("over")->as<json::Array>();
    ASSERT_EQ(over.size(), 1u);
    EXPECT_EQ(*over[0].member("axis")->as<std::string>(), "x");
    EXPECT_NEAR(*over[0].member("by")->as<double>(), 44, 1e-6);

    run(session, commands::make("edit_extrude", R"({"feature":"extrude-1","width":126})"));
    bodies = *check(session).member("bodies")->as<json::Array>();
    ASSERT_EQ(bodies.size(), 1u);
    EXPECT_TRUE(*bodies[0].member("fits")->as<bool>());
    EXPECT_TRUE(bodies[0].member("over")->as<json::Array>()->empty());
}
