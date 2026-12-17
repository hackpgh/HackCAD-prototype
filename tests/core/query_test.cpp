// hc_query(), the one read-only query of the C interface (R-APP-916).
#include "hackcad/hc_api.h"

#include "core/context.h"
#include "core/queries.h"
#include "core/schema.h"

#include <set>
#include <string>

#include <gtest/gtest.h>

#include "commands.h"
#include "temporary.h"

namespace {

using Context = std::unique_ptr<hc_context, decltype(&hc_destroy)>;

// A 3D print project `bit-bins` with two tool sets.
Context bins() {
    Context context(hc_create(), &hc_destroy);
    const char *sets[] = {"motion", "electronics"};
    const hc_start start{"print3d", nullptr, "bit-bins", sets, 2};
    EXPECT_EQ(hc_new_project(context.get(), nullptr, &start), HC_OK) << hc_last_error();
    return context;
}

// The same with a part and an extrude, so two commands in its log.
Context bins_with_a_block() {
    auto context = bins();
    EXPECT_EQ(hc_execute(context.get(), commands::part("Bin").c_str(), nullptr), HC_OK);
    EXPECT_EQ(hc_execute(context.get(), commands::extrude("part-1", 40, 20, 10).c_str(), nullptr), HC_OK);
    return context;
}

// A view as text, which must fit the schema.
std::string read_view(const Context &context, const std::string &view) {
    const char *text = nullptr;
    EXPECT_EQ(hc_query(context.get(), view.c_str(), "{}", &text), HC_OK) << hc_last_error();
    if (!text)
        return "";
    const auto value = json::parse(text);
    EXPECT_TRUE(value) << text;
    if (value) {
        EXPECT_EQ(schema::check(*value, *schema::definition("view:" + view)).value_or(""), "");
    }
    return text;
}

} // namespace

// TC-1
TEST(hc_query, gives_the_project_and_the_outline) {
    const auto empty = bins(), block = bins_with_a_block();
    const std::string project = R"({"name":"bit-bins","precision":"0.01","toolSets":["motion","electronics"],)"
                                R"("type":"print3d","units":"mm","usedType":"print3d"})";
    EXPECT_EQ(read_view(empty, "project"), project);
    EXPECT_EQ(read_view(block, "project"), project);
    EXPECT_EQ(read_view(empty, "outline"), R"({"name":"bit-bins","parts":[],"toolSets":["motion","electronics"]})");
    EXPECT_EQ(read_view(block, "outline"),
              R"({"name":"bit-bins","parts":[{"features":[{"id":"extrude-1","name":"Extrude 1","type":"extrude"}],)"
              R"("id":"part-1","name":"Bin"}],"toolSets":["motion","electronics"]})");
}

// C2: the same content as the functions that were there before, also after changes and for a type that is missing here.
TEST(hc_query, agrees_with_the_functions_for_one_view) {
    const auto context = bins_with_a_block();
    for (const auto &command :
         {commands::make("set_units", R"({"units":"in_fractions"})"), commands::make("rename_part", R"({"part":"part-1","name":"B"})"),
          commands::make("set_type", R"({"type":"jewelry","basedOn":"machining","toolSets":["wood"]})")}) {
        ASSERT_EQ(hc_execute(context.get(), command.c_str(), nullptr), HC_OK) << hc_last_error();
        const char *outline = nullptr;
        ASSERT_EQ(hc_get_outline(context.get(), &outline), HC_OK);
        EXPECT_EQ(read_view(context, "outline"), outline);
        hc_project project;
        ASSERT_EQ(hc_get_project(context.get(), nullptr, &project), HC_OK);
        const auto view = json::parse(read_view(context, "project")).value();
        EXPECT_EQ(*view.member("type")->as<std::string>(), project.type);
        EXPECT_EQ(*view.member("usedType")->as<std::string>(), project.used_type);
        EXPECT_EQ(*view.member("units")->as<std::string>(), project.units);
        EXPECT_EQ(*view.member("precision")->as<std::string>(), project.precision);
        EXPECT_EQ(json::write(*view.member("toolSets")), json::write(*json::parse(outline)->member("toolSets")));
    }
    EXPECT_NE(read_view(context, "project").find(R"("type":"jewelry","units":"in_fractions","usedType":"machining")"), std::string::npos);

    // A file names the project.
    Temporary folder;
    ASSERT_EQ(hc_save(context.get(), folder.path("ring 2.hackcad").c_str()), HC_OK) << hc_last_error();
    EXPECT_NE(read_view(context, "project").find(R"("name":"ring 2")"), std::string::npos);
}

// TC-2
TEST(hc_query, changes_nothing) {
    const auto context = bins_with_a_block();
    const auto &document = context->session->document();
    const auto model = document.snapshot();
    const auto revision = document.revision();
    const auto log = document.log();
    ASSERT_EQ(log.size(), 2u);
    const auto events = json::write({document.events()});
    for (const std::string view : {"project", "outline"}) {
        const auto first = read_view(context, view);
        EXPECT_EQ(read_view(context, view), first);
        EXPECT_EQ(read_view(context, view), first);
    }
    EXPECT_EQ(document.snapshot(), model);
    EXPECT_EQ(document.revision(), revision);
    EXPECT_EQ(document.log(), log);
    ASSERT_EQ(hc_wait_rebuild(context.get(), 60000), HC_OK);
    const char *polled = nullptr;
    ASSERT_EQ(hc_poll_events(context.get(), &polled), HC_OK);
    EXPECT_TRUE(std::string(polled).starts_with(events.substr(0, events.size() - 1))) << "those of the rebuild follow";
    read_view(context, "outline");
    ASSERT_EQ(hc_poll_events(context.get(), &polled), HC_OK);
    EXPECT_STREQ(polled, "[]");
    hc_save_state state;
    const auto untouched = bins();
    read_view(untouched, "project");
    ASSERT_EQ(hc_get_save_state(untouched.get(), &state), HC_OK);
    EXPECT_FALSE(state.unsaved);
}

// TC-3
TEST(hc_query, refuses_bad_queries_with_a_reason) {
    const auto open = bins(), closed = bins();
    ASSERT_EQ(hc_close(closed.get()), HC_OK);
    const int version = hc_schema_version();
    EXPECT_EQ(version, 1) << "the views are new messages and change no earlier one";
    const struct {
        hc_context *context;
        const char *view, *arguments;
        hc_status status;
        const char *named;
    } cases[] = {
        {open.get(), "projects", "{}", HC_NOT_FOUND, "`projects`"},
        {open.get(), "", "{}", HC_NOT_FOUND, "view"},
        {open.get(), "Project", "{}", HC_NOT_FOUND, "`Project`"},
        {open.get(), "history", "{}", HC_NOT_FOUND, "`history`"},
        {open.get(), "project", "", HC_BAD_ARGUMENT, "JSON"},
        {open.get(), "outline", "{\"a\":", HC_BAD_ARGUMENT, "JSON"},
        {open.get(), "project", "[]", HC_BAD_ARGUMENT, "`args`"},
        {open.get(), "project", "null", HC_BAD_ARGUMENT, "`args`"},
        {open.get(), "outline", R"({"part":"part-1"})", HC_BAD_ARGUMENT, "`args.part`"},
        {open.get(), "projects", "not json", HC_NOT_FOUND, "`projects`"},
        {nullptr, "project", "{}", HC_BAD_ARGUMENT, "context"},
        {open.get(), nullptr, "{}", HC_BAD_ARGUMENT, "view"},
        {open.get(), "project", nullptr, HC_BAD_ARGUMENT, "arguments"},
        {closed.get(), "project", "{}", HC_NO_DOCUMENT, "closed"},
        {closed.get(), "outline", "{}", HC_NO_DOCUMENT, "closed"},
    };
    for (const auto &c : cases) {
        const std::string what = std::string(c.view ? c.view : "null") + " " + (c.arguments ? c.arguments : "null");
        const char *result = "";
        EXPECT_EQ(hc_query(c.context, c.view, c.arguments, &result), c.status) << what;
        EXPECT_EQ(result, nullptr) << what;
        EXPECT_NE(std::string(hc_last_error()).find(c.named), std::string::npos) << what << ": " << hc_last_error();
    }
    EXPECT_EQ(hc_query(open.get(), "project", "{}", nullptr), HC_BAD_ARGUMENT);
    EXPECT_NE(read_view(open, "project"), "") << "the context still works";
    EXPECT_EQ(hc_schema_version(), version);
}

// C1 and C6: a view is in the core and in the schema, or in neither.
TEST(hc_query, every_view_is_in_the_schema) {
    std::set<std::string> built{"rebuild"}; // about the bodies, not the document: hc_query() answers it itself
    std::set<std::string> described, with_arguments;
    for (const auto &[name, view] : core::views()) {
        built.insert(name);
        ASSERT_TRUE(view.arguments) << name;
        EXPECT_EQ(view.arguments, schema::definition("query:" + name));
    }
    for (const auto &[name, rule] : *schema::published().member("$defs")->as<json::Object>()) {
        if (name.starts_with("view:"))
            described.insert(name.substr(5));
        if (name.starts_with("query:"))
            with_arguments.insert(name.substr(6));
    }
    EXPECT_EQ(built, (std::set<std::string>{"expression", "outline", "parameter_paste", "parameter_set", "parameters", "project", "rebuild", "repair", "shared_size", "sketch", "sketch_clash", "sketch_dimension", "sketch_edit", "sketch_face", "sketch_fits", "sketch_projection", "sketch_rule", "sketch_rules",
                                             "sketch_shape", "sketch_state"}));
    EXPECT_EQ(described, built);
    EXPECT_EQ(with_arguments, built);
}
