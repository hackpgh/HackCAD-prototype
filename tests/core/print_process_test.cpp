// How a body is made (the process, as far as the Print tab needs it) and when the Print tab is there (R-TYPE-010).
#include "core/print/orient_views.h"
#include "core/print/process.h"
#include "core/print/slots.h"

#include "core/files.h"
#include "core/schema.h"
#include "core/session.h"

#include <cstdint>
#include <string>
#include <utility>
#include <variant>

#include <gtest/gtest.h>

#include "commands.h"

namespace {

void run(core::Session &session, const std::string &command) {
    ASSERT_TRUE(std::holds_alternative<std::uint64_t>(session.execute(command))) << command;
}

std::string refused(core::Session &session, const std::string &command) {
    const auto done = session.execute(command);
    const auto *refusal = std::get_if<core::Refusal>(&done);
    return refusal ? refusal->reason : "ok";
}

json::Value processes(const core::Session &session) {
    const json::Value args{json::Object{}};
    auto result = core::print::read_print_processes(session, args);
    EXPECT_EQ(schema::check(result, *schema::definition("view:print_processes")).value_or(""), "") << json::write(result);
    return result;
}

bool print_tab(const core::Session &session) { return *processes(session).member("printTab")->as<bool>(); }

std::string process(const json::Value &view, const std::string &id) {
    for (const auto &body : *view.member("bodies")->as<json::Array>())
        if (*body.member("id")->as<std::string>() == id)
            return *body.member("process")->as<std::string>();
    return "none";
}

std::size_t mapped(const core::Session &session) {
    return core::print::read_slot_map(session, json::Value{json::Object{}}).member("bodies")->as<json::Array>()->size();
}

core::Session of_type(const std::string &type) {
    core::Model model;
    model.based_on = type;
    model.type = type;
    return core::Session(core::Project{std::move(model), nullptr});
}

json::Value orient_view(const core::Session &session, const char *name, const std::string &args) {
    const auto given = json::parse(args);
    EXPECT_TRUE(given);
    EXPECT_EQ(schema::check(*given, *schema::definition(std::string("query:") + name)).value_or(""), "") << args;
    for (const auto &one : core::print::orient_views())
        if (one.name == name) {
            auto read = one.read(session, *given);
            EXPECT_EQ(schema::check(read, *schema::definition(std::string("view:") + name)).value_or(""), "") << json::write(read);
            return read;
        }
    ADD_FAILURE() << name;
    return {};
}

} // namespace

// R-TYPE-010 C1, C2: the Print tab is there in a 3D print project, and in another while one body is printed.
TEST(print_process, the_print_tab) {
    auto session = of_type("woodworking");
    run(session, commands::part("Shelf"));
    run(session, commands::extrude("part-1", 40, 20, 10));
    EXPECT_EQ(process(processes(session), "extrude-1"), "cut");
    EXPECT_EQ(*processes(session).member("default")->as<std::string>(), "cut");
    EXPECT_FALSE(print_tab(session));
    EXPECT_EQ(mapped(session), 0u) << "the Print tab lists only printed bodies";
    run(session, commands::make("set_process", R"({"bodies":["extrude-1"],"process":"print"})"));
    EXPECT_TRUE(print_tab(session));
    EXPECT_EQ(mapped(session), 1u);
    session.undo();
    EXPECT_FALSE(print_tab(session));

    core::Session printing;
    run(printing, commands::part("Clip"));
    run(printing, commands::extrude("part-1", 20, 20, 20));
    EXPECT_EQ(process(processes(printing), "extrude-1"), "print");
    run(printing, commands::make("set_process", R"({"bodies":["extrude-1"],"process":"laser"})"));
    EXPECT_TRUE(print_tab(printing)) << "a 3D print project keeps it";
    EXPECT_EQ(process(processes(printing), "extrude-1"), "laser");
}

TEST(print_process, refused) {
    core::Session session;
    run(session, commands::part("Clip"));
    run(session, commands::extrude("part-1", 20, 20, 20));
    EXPECT_EQ(refused(session, commands::make("set_process", R"({"bodies":["extrude-9"],"process":"print"})")), "There is no body extrude-9.");
    EXPECT_EQ(refused(session, commands::make("set_process", R"({"bodies":["extrude-1","extrude-9"],"process":"ref"})")), "There is no body extrude-9.");
    EXPECT_EQ(process(processes(session), "extrude-1"), "print") << "all of them, or none";
}

// R-PRT-006 C6, C8 and R-PRT-007 C4 in the document: the candidates, a picked face, the chosen one, the supports.
TEST(print_process, orientation_in_the_document) {
    core::Session session;
    run(session, commands::part("Box"));
    run(session, commands::extrude("part-1", 60, 40, 20));
    const auto found = orient_view(session, "print_orient", R"({"body":"extrude-1"})");
    ASSERT_EQ(found.member("candidates")->as<json::Array>()->size(), 3u) << json::write(found);
    EXPECT_EQ(found.member("chosen"), nullptr);
    EXPECT_NEAR(*found.member("candidates")->as<json::Array>()->front().member("contact")->as<double>(), 2400, 1e-6);
    const auto picked = orient_view(session, "print_orient", R"({"body":"extrude-1","face":1})");
    ASSERT_TRUE(picked.member("picked")) << json::write(picked);
    run(session, commands::make("set_orientation", R"({"body":"extrude-1","down":[1,0,0]})"));
    const auto chosen = orient_view(session, "print_orient", R"({"body":"extrude-1"})");
    ASSERT_TRUE(chosen.member("chosen")) << json::write(chosen);
    EXPECT_NEAR(*chosen.member("chosen")->member("height")->as<double>(), 60, 1e-6);
    const auto supports = orient_view(session, "print_supports", R"({})");
    ASSERT_EQ(supports.member("bodies")->as<json::Array>()->size(), 1u);
    EXPECT_EQ(*supports.member("bodies")->as<json::Array>()->front().member("areas")->as<double>(), 0);
    EXPECT_EQ(*supports.member("limit")->as<double>(), 45);
    EXPECT_EQ(refused(session, commands::make("set_orientation", R"({"body":"extrude-1","down":[0,0,0]})")),
              "A direction is three numbers that are not all 0.");
    run(session, commands::make("set_process", R"({"bodies":["extrude-1"],"process":"cut"})"));
    EXPECT_EQ(refused(session, commands::make("set_orientation", R"({"body":"extrude-1","down":null})")),
              "There is no printed body extrude-1.");
}
