// Printer profiles and their gaps (R-PRT-001, R-PRT-002).
#include "core/printers.h"

#include "core/schema.h"
#include "hackcad/hc_api.h"
#include "params_fixtures.h"
#include "temporary.h"

#include <filesystem>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

using namespace params_fixtures;

namespace {

const core::Printer &printer(const core::Printers &printers, const std::string &id) {
    const auto *found = core::find_printer(printers, id);
    if (!found)
        throw std::runtime_error("no printer " + id);
    return *found;
}

// The text of a shipped file.
std::string shipped(const std::string &name) { return bytes_of(std::string(HACKCAD_DATA) + "/printers/" + name); }

// A text with the first `from` replaced by `to`.
std::string replaced(std::string text, const std::string &from, const std::string &to) {
    const auto at = text.find(from);
    if (at == std::string::npos)
        throw std::runtime_error("no " + from);
    return text.replace(at, from.size(), to);
}

// The command that chooses a printer.
std::string choose(const core::Printer &chosen) {
    return commands::make("set_printer", json::write(json::Value{json::Object{{"printer", core::source_json(chosen)}}}));
}

std::string reason(const core::Parameter &parameter) {
    const auto *problem = std::get_if<core::params::Problem>(&parameter.value);
    return problem ? problem->reason : "";
}

} // namespace

// R-PRT-001 TC-1
TEST(printers, the_shipped_profiles_have_the_right_numbers) {
    const auto &printers = core::builtin_printers();
    ASSERT_EQ(printers.printers.size(), 2u);
    EXPECT_TRUE(printers.faulty.empty());
    struct Expected {
        const char *id, *name;
        double x, y, z;
        int slots;
    };
    for (const auto &expected : {Expected{.id = "prusa-mk4", .name = "Prusa MK4", .x = 250, .y = 210, .z = 220, .slots = 1},
                                 Expected{.id = "bambu-p1s-ams", .name = "Bambu P1S + AMS", .x = 256, .y = 256, .z = 256, .slots = 4}}) {
        const auto &one = printer(printers, expected.id);
        EXPECT_EQ(one.name, expected.name);
        EXPECT_DOUBLE_EQ(one.x, expected.x);
        EXPECT_DOUBLE_EQ(one.y, expected.y);
        EXPECT_DOUBLE_EQ(one.z, expected.z);
        EXPECT_DOUBLE_EQ(one.nozzle, 0.4);
        EXPECT_EQ(one.slots, expected.slots);
        EXPECT_EQ(one.owner, core::PrinterOwner::built_in);
        for (const auto *field : {"build_volume", "nozzle", "slots", "clearances"}) {
            const auto source = one.sources.find(field);
            ASSERT_NE(source, one.sources.end()) << expected.id << " " << field;
            EXPECT_FALSE(source->second.empty()) << expected.id << " " << field;
        }
    }
    EXPECT_EQ(schema::check(core::to_json(printers), *schema::definition("printers")).value_or(""), "");
}

// R-PRT-001 TC-2
TEST(printers, a_broken_profile_is_named_and_skipped) {
    Temporary folder;
    std::filesystem::create_directories(folder.folder() / "printers");
    const auto mk4 = shipped("prusa-mk4.json");
    put(folder.path("printers/prusa-mk4.json"), mk4);
    put(folder.path("printers/no-nozzle.json"), replaced(replaced(mk4, R"("nozzle": 0.4,)", ""), "prusa-mk4", "no-nozzle"));
    put(folder.path("printers/flat.json"), replaced(replaced(mk4, R"("x": 250)", R"("x": 0)"), "prusa-mk4", "flat"));
    put(folder.path("printers/many.json"), replaced(replaced(mk4, R"("slots": 1)", R"("slots": 17)"), "prusa-mk4", "many"));
    const auto printers = core::load_printers(disk::utf8(folder.folder()), "");
    EXPECT_TRUE(printers.reached);
    EXPECT_EQ(printers.printers.size(), 2u) << "the shipped two, the MK4 once";
    EXPECT_EQ(printer(printers, "prusa-mk4").owner, core::PrinterOwner::space);
    ASSERT_EQ(printers.faulty.size(), 3u);
    const std::map<std::string, std::string> wanted{{"flat.json", "`build_volume.x`"}, {"many.json", "`slots`"}, {"no-nozzle.json", "`nozzle`"}};
    for (const auto &faulty : printers.faulty) {
        ASSERT_TRUE(wanted.contains(faulty.file)) << faulty.file;
        EXPECT_NE(faulty.reason.find(wanted.at(faulty.file)), std::string::npos) << faulty.reason;
    }
    EXPECT_EQ(schema::check(core::to_json(printers), *schema::definition("printers")).value_or(""), "");

    const std::string start = R"({"id":"a","name":"A",)";
    for (const auto &[content, named] :
         {std::pair<std::string, std::string>{R"({"id":"a"})", "`name`"},
          {"[]", "object"},
          {"", "JSON"},
          {start + R"("build_volume":{"x":1,"y":1,"z":-1},"nozzle":0.4,"slots":1,"clearances":{}})", "`build_volume.z`"},
          {start + R"("build_volume":{"x":1,"y":1},"nozzle":0.4,"slots":1,"clearances":{}})", "`build_volume.z`"},
          {start + R"("build_volume":{"x":1,"y":1,"z":1},"nozzle":0,"slots":1,"clearances":{}})", "`nozzle`"},
          {start + R"("build_volume":{"x":1,"y":1,"z":1},"nozzle":0.4,"slots":1.5,"clearances":{}})", "`slots`"},
          {start + R"("build_volume":{"x":1,"y":1,"z":1},"nozzle":0.4,"slots":1})", "`clearances`"},
          {start + R"("build_volume":{"x":1,"y":1,"z":1},"nozzle":0.4,"slots":1,"clearances":{"slip":3}})", "`clearances.slip`"}}) {
        const auto result = core::make_printers({{.name = "a.json", .text = content}});
        ASSERT_EQ(result.faulty.size(), 1u) << content;
        EXPECT_NE(result.faulty[0].reason.find(named), std::string::npos) << result.faulty[0].reason;
        EXPECT_EQ(result.printers.size(), 2u);
    }
}

// The member's own profiles come last, and a space without a folder of printers has the shipped ones.
TEST(printers, layers_of_profiles) {
    Temporary space, member;
    EXPECT_EQ(core::load_printers(disk::utf8(space.folder()), disk::utf8(member.folder())).printers.size(), 2u);
    EXPECT_FALSE(core::load_printers(space.path("gone"), "").reached);
    const auto edited = core::with_clearances(printer(core::builtin_printers(), "prusa-mk4"), {{"slip", 0.15}}, "2026-12-20");
    ASSERT_TRUE(std::holds_alternative<core::Printer>(edited));
    EXPECT_FALSE(core::save_printer(disk::utf8(member.folder()), std::get<core::Printer>(edited)).has_value());
    const auto both = core::load_printers(disk::utf8(space.folder()), disk::utf8(member.folder()));
    EXPECT_EQ(both.printers.size(), 2u);
    EXPECT_EQ(printer(both, "prusa-mk4").owner, core::PrinterOwner::member);
    EXPECT_DOUBLE_EQ(printer(both, "prusa-mk4").clearances.at("slip").value, 0.15);
}

// R-PRT-002 TC-1
TEST(printers, default_gaps_and_presets) {
    const auto &mk4 = printer(core::builtin_printers(), "prusa-mk4");
    const std::map<std::string, double> wanted{{"slip", 0.2}, {"clear", 0.25}, {"run", 0.22}, {"hinge", 0.4}, {"press", 0.05}};
    for (const auto &[name, value] : wanted) {
        EXPECT_DOUBLE_EQ(mk4.clearances.at(name).value, value) << name;
        EXPECT_EQ(mk4.clearances.at(name).origin, "default") << name;
    }
    EXPECT_EQ(core::preset("Tight").value_or(""), "press");
    EXPECT_EQ(core::preset("Normal").value_or(""), "slip");
    EXPECT_EQ(core::preset("Loose").value_or(""), "hinge");
    EXPECT_FALSE(core::preset("Snug"));
}

// R-PRT-002 TC-2
TEST(printers, expressions_follow_the_printer) {
    core::Session session;
    const auto &document = session.document();
    const auto &mk4 = printer(core::builtin_printers(), "prusa-mk4");
    run(session, choose(mk4));
    run(session, add("bore", "22 - printer.press", "length"));
    EXPECT_NEAR(value(document, "bore"), 21.95, 1e-9);
    auto other = mk4;
    other.id = "other";
    other.name = "Other";
    other.clearances["press"].value = 0.12;
    run(session, choose(other));
    EXPECT_NEAR(value(document, "bore"), 21.88, 1e-9);
    EXPECT_EQ(refusal(session, edit("printer.press", "0.3")), "printer.press is set in the printer profile Other");
    for (const std::string name : {"slip", "clear", "run", "hinge", "nozzle"}) {
        run(session, add("uses_" + name, "printer." + name, "length"));
        EXPECT_GT(value(document, "uses_" + name), 0) << name;
    }
}

// R-PRT-002 TC-3
TEST(printers, no_printer) {
    core::Session session;
    const auto &document = session.document();
    run(session, choose(printer(core::builtin_printers(), "prusa-mk4")));
    run(session, add("gap", "printer.slip", "length"));
    EXPECT_DOUBLE_EQ(value(document, "gap"), 0.2);
    run(session, commands::make("set_printer", "{}"));
    EXPECT_EQ(reason(named(document, "gap")), "No printer is chosen");
    ASSERT_TRUE(named(document, "gap").last);
    EXPECT_DOUBLE_EQ(named(document, "gap").last->value, 0.2);
}

// R-PRT-002 C6 to C8, the core of TC-4: an edit makes the member's copy and leaves the shipped profiles as they were.
TEST(printers, editing_makes_a_copy_for_one_printer) {
    const auto &mk4 = printer(core::builtin_printers(), "prusa-mk4");
    const auto refused = core::with_clearances(mk4, {{"slip", 2.5}}, "2026-12-20");
    ASSERT_TRUE(std::holds_alternative<core::Refusal>(refused));
    EXPECT_EQ(std::get<core::Refusal>(refused).reason, "Enter a gap between 0 and 2 mm");
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(core::with_clearances(mk4, {{"slip", -0.1}}, "2026-12-20")));
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(core::with_clearances(mk4, {{"wobble", 0.1}}, "2026-12-20")));
    EXPECT_EQ(core::gap_problem(2).value_or(""), "");
    EXPECT_EQ(core::gap_problem(0).value_or(""), "");

    const auto edited = std::get<core::Printer>(core::with_clearances(mk4, {{"slip", 0.15}, {"press", 0.05}}, "2026-12-20"));
    EXPECT_EQ(edited.id, mk4.id);
    EXPECT_EQ(edited.owner, core::PrinterOwner::member);
    EXPECT_DOUBLE_EQ(edited.clearances.at("slip").value, 0.15);
    EXPECT_EQ(edited.clearances.at("slip").origin, "edited");
    EXPECT_EQ(edited.clearances.at("slip").date, "2026-12-20");
    EXPECT_EQ(edited.clearances.at("press").origin, "default") << "a value that stays the same keeps where it came from";

    Temporary member;
    ASSERT_FALSE(core::save_printer(disk::utf8(member.folder()), edited).has_value());
    const auto again = core::load_printers("", disk::utf8(member.folder()));
    const auto &copy = printer(again, "prusa-mk4");
    EXPECT_EQ(copy.clearances.at("slip").origin, "edited");
    EXPECT_EQ(copy.clearances.at("slip").date, "2026-12-20");
    EXPECT_EQ(copy.sources, mk4.sources);
    EXPECT_DOUBLE_EQ(printer(core::builtin_printers(), "prusa-mk4").clearances.at("slip").value, 0.2);
    EXPECT_DOUBLE_EQ(printer(again, "bambu-p1s-ams").clearances.at("slip").value, 0.2);

    // What a project keeps of it: the values formulas read, the bed, and the marks of a test fit.
    auto fitted = edited;
    fitted.clearances["run"] = {.value = 0.18, .origin = "Test fit", .date = "2026-12-03"};
    const auto source = core::source_json(fitted);
    EXPECT_EQ(schema::check(source, *schema::definition("source")).value_or(""), "");
    EXPECT_DOUBLE_EQ(*source.member("values")->member("slip")->as<double>(), 0.15);
    EXPECT_DOUBLE_EQ(*source.member("values")->member("nozzle")->as<double>(), 0.4);
    EXPECT_DOUBLE_EQ(*source.member("buildVolume")->member("y")->as<double>(), 210);
    EXPECT_EQ(*source.member("testFit")->member("run")->member("date")->as<std::string>(), "2026-12-03");
}

// The same through the C interface, as the window reads and saves them.
TEST(printers, through_the_c_interface) {
    Temporary member;
    hc_printers *printers = hc_load_printers(nullptr, disk::utf8(member.folder()).c_str());
    ASSERT_NE(printers, nullptr);
    const auto text = json::parse(hc_printers_text(printers)).value();
    EXPECT_EQ(schema::check(text, *schema::definition("printers")).value_or(""), "");
    EXPECT_EQ(text.member("printers")->as<json::Array>()->size(), 2u);

    const auto folder = disk::utf8(member.folder());
    EXPECT_EQ(hc_save_printer(printers, folder.c_str(), R"({"printer":"prusa-mk4","clearances":{"slip":2.5},"date":"2026-12-20"})"),
              HC_BAD_COMMAND);
    EXPECT_STREQ(hc_last_error(), "Enter a gap between 0 and 2 mm");
    EXPECT_EQ(hc_save_printer(printers, folder.c_str(), R"({"printer":"none","clearances":{},"date":"2026-12-20"})"), HC_BAD_COMMAND);
    EXPECT_EQ(hc_save_printer(printers, folder.c_str(), "{"), HC_BAD_COMMAND);
    EXPECT_EQ(hc_save_printer(printers, "", "{}"), HC_BAD_ARGUMENT);
    EXPECT_EQ(hc_save_printer(printers, folder.c_str(), R"({"printer":"prusa-mk4","clearances":{"slip":0.15},"date":"2026-12-20"})"), HC_OK)
        << hc_last_error();
    hc_free_printers(printers);

    printers = hc_load_printers("", folder.c_str());
    const auto again = json::parse(hc_printers_text(printers)).value();
    const auto &first = again.member("printers")->as<json::Array>()->front();
    EXPECT_EQ(*first.member("owner")->as<std::string>(), "member");
    EXPECT_EQ(*first.member("clearances")->member("slip")->member("origin")->as<std::string>(), "edited");
    hc_free_printers(printers);
    hc_free_printers(nullptr);
    EXPECT_STREQ(hc_printers_text(nullptr), "");
}
