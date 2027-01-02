// The published schema, and every message against it (R-APP-003 TC-2).
#include "core/schema.h"

#include "core/document.h"
#include "core/eval/views.h"
#include "core/modules.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "examples/all.h"
#include "walks/all.h"

namespace {

std::optional<std::string> check(const json::Value &value, const char *definition) {
    return schema::check(value, *schema::definition(definition));
}

// Whether a value without one of its members fails the check; `path` leads from the message to the value.
void expect_all_needed(const json::Value &message, const char *definition, const std::vector<std::string> &names,
                       const std::string &inside = "") {
    for (const auto &name : names) {
        json::Value reduced = message;
        auto *object = std::get_if<json::Object>(&reduced.content);
        if (!inside.empty())
            object = std::get_if<json::Object>(&object->at(inside).content);
        ASSERT_EQ(object->erase(name), 1u) << name;
        EXPECT_TRUE(check(reduced, definition)) << json::write(reduced);
    }
}

std::vector<std::string> required(const json::Value &rule) {
    std::vector<std::string> result;
    const auto *names = rule.member("required");
    if (!names)
        return result;
    for (const auto &name : *names->as<json::Array>())
        result.push_back(*name.as<std::string>());
    return result;
}

json::Value parse(const std::string &text) { return json::parse(text).value(); }

} // namespace

TEST(schema, the_core_has_the_published_file_and_its_version) {
    std::ifstream file(HACKCAD_SCHEMA_FILE, std::ios::binary);
    const std::string text{std::istreambuf_iterator<char>(file), {}};
    ASSERT_FALSE(text.empty());
    EXPECT_EQ(text, schema::TEXT);
    const auto version = *parse(text).member("$defs")->member("version")->member("const")->as<double>();
    EXPECT_EQ(hc_schema_version(), version);
    EXPECT_EQ(hc_schema_version(), 1);
}

TEST(schema, every_command_fits_and_needs_its_fields) {
    std::set<std::string> with_example, registered, in_schema, in_list;
    for (const auto &set : examples::all()) {
        core::Document document;
        for (const auto &[type, args] : set.commands) {
            with_example.insert(type);
            const auto text = commands::make(type, args, "g");
            const auto command = parse(text);
            EXPECT_EQ(check(command, "command").value_or(""), "");
            EXPECT_FALSE(schema::check(command, schema::published()));
            EXPECT_TRUE(std::holds_alternative<std::uint64_t>(document.execute(text))) << text;
            expect_all_needed(command, "command", required(*schema::definition("envelope")));
            const auto *rule = schema::definition("command:" + type);
            ASSERT_TRUE(rule) << type;
            const auto *arguments = rule->member("properties")->member("args");
            if (const auto *shared = arguments->member("$ref")) // a view takes the same arguments
                arguments = schema::definition(shared->as<std::string>()->substr(std::string("#/$defs/").size()));
            ASSERT_TRUE(arguments) << type;
            expect_all_needed(command, "command", required(*arguments), "args");
        }
    }
    for (const auto &[type, command] : core::builtin_commands()) {
        registered.insert(type);
        EXPECT_EQ(command.rule, schema::definition("command:" + type));
    }
    for (const auto &[name, rule] : *schema::published().member("$defs")->as<json::Object>())
        if (name.starts_with("command:"))
            in_schema.insert(name.substr(8));
    for (const auto &form : *schema::definition("command")->member("oneOf")->as<json::Array>())
        in_list.insert(form.member("$ref")->as<std::string>()->substr(16));
    EXPECT_EQ(with_example, registered);
    EXPECT_EQ(in_schema, registered);
    EXPECT_EQ(in_list, registered);
}

// Every module has its examples, beside it in tests/core/examples/, and two modules never have a command or a view of one name.
TEST(schema, every_module_has_examples_of_its_commands) {
    std::set<std::string> modules, with_examples;
    for (const auto &module : core::modules()) {
        EXPECT_TRUE(modules.insert(module.name).second) << module.name;
        for (const auto &set : examples::all())
            if (set.module == module.name) {
                with_examples.insert(set.module);
                std::set<std::string> types;
                for (const auto &[type, args] : set.commands)
                    types.insert(type);
                for (const auto &command : module.commands)
                    EXPECT_TRUE(types.contains(command.name)) << module.name << " has no example of " << command.name;
            }
    }
    EXPECT_EQ(with_examples, modules);
    EXPECT_EQ(examples::all().size(), modules.size());

    const auto &some = core::modules().front();
    const std::vector<core::Module> twice{some, {"other", {some.commands.front()}, {}}};
    EXPECT_THROW(core::commands_of(twice), std::logic_error);
    const std::vector<core::Module> views_twice{some, {"other", {}, {some.views.front()}}};
    EXPECT_THROW(core::views_of(views_twice), std::logic_error);
    EXPECT_EQ(core::commands_of({some}).size(), some.commands.size());
    const auto &all = core::modules();
    const auto apart = std::ranges::find_if(all, [](const auto &module) { return !module.apart.empty(); });
    ASSERT_NE(apart, all.end());
    const std::vector<core::Module> apart_twice{*apart, {"other", {}, {}, {apart->apart.front()}}};
    EXPECT_THROW(core::apart_views_of(apart_twice), std::logic_error);
}

// Every module with commands has its walk for the document test, beside it in tests/core/walks/, and no walk is left without a module.
// (That the walks make each command is checked by document.five_hundred_mixed_changes_there_and_back, by module.)
TEST(schema, every_module_has_a_walk) {
    std::set<std::string> with_commands, with_walks;
    for (const auto &module : core::modules())
        if (!module.commands.empty())
            with_commands.insert(module.name);
    for (const auto &walk : walks::all())
        EXPECT_TRUE(with_walks.insert(walk.module).second) << "two walks of the module " << walk.module;
    for (const auto &name : with_commands)
        EXPECT_TRUE(with_walks.contains(name)) << "the module " << name << " has commands and no walk in tests/core/walks/all.h";
    for (const auto &name : with_walks) {
        const auto module = std::ranges::find_if(core::modules(), [&](const auto &m) { return name == m.name; });
        EXPECT_TRUE(module != core::modules().end()) << "a walk of the module " << name << ", which core::modules() does not have";
    }
}

namespace {

// Whether a rule, or one it refers to, takes a face or an edge of a body by name.
bool names_faces_or_edges(const json::Value &rule, std::set<std::string> &seen) {
    if (const auto *object = rule.as<json::Object>()) {
        if (const auto *target = rule.member("$ref")) {
            const auto name = target->as<std::string>()->substr(std::string("#/$defs/").size());
            if (name == "face_name" || name == "edge_name" || name == "edge_names")
                return true;
            if (seen.insert(name).second && names_faces_or_edges(*schema::definition(name), seen))
                return true;
        }
        for (const auto &[key, value] : *object)
            if (names_faces_or_edges(value, seen))
                return true;
    } else if (const auto *array = rule.as<json::Array>()) {
        for (const auto &value : *array)
            if (names_faces_or_edges(value, seen))
                return true;
    }
    return false;
}

bool names_faces_or_edges(const json::Value *rule) {
    std::set<std::string> seen;
    return rule && names_faces_or_edges(*rule, seen);
}

} // namespace

// A-API-1 K5 (#226): a command that takes a face or an edge by name, and a view that gives one from the bodies, say in
// their module's table that they need the bodies, so that hc_execute and hc_query answer HC_BUSY for them while a rebuild
// runs instead of reading bodies that are being replaced. A forgotten declaration fails here, not as a race at run time.
TEST(schema, what_names_faces_or_edges_says_it_needs_the_bodies) {
    std::multimap<std::string, std::string> examples;
    for (const auto &set : examples::all())
        for (const auto &[type, args] : set.commands)
            examples.emplace(type, args);
    std::set<std::string> commands_naming, views_naming;
    for (const auto &[type, command] : core::builtin_commands()) {
        if (!names_faces_or_edges(command.rule))
            continue;
        commands_naming.insert(type);
        EXPECT_TRUE(command.needs_bodies) << type << " takes faces or edges by name and does not say it needs the bodies";
        if (!command.needs_bodies)
            continue;
        const auto [first, last] = examples.equal_range(type);
        for (auto example = first; example != last; ++example)
            if (example->second.find("\"path\":") != std::string::npos) // it names a face or an edge
                EXPECT_TRUE(command.needs_bodies(parse(example->second))) << type << " " << example->second;
    }
    // draw_shape names no face: `across` asks for the one the sketch lies on, found from the bodies.
    EXPECT_TRUE(core::builtin_commands().at("draw_shape").needs_bodies) << "draw_shape across a face";
    EXPECT_EQ(commands_naming, (std::set<std::string>{"add_artwork", "add_board_job", "add_carved_relief", "add_chamfer", "add_diffuser", "add_draft", "add_edge_profile", "add_extrude", "add_fillet", "add_hole", "add_inlay", "add_job", "add_mirror", "add_operation", "add_push_pull", "add_setup", "add_shell", "add_sketch", "add_socket",
                                                "add_split", "add_sweep", "attach_sketch", "change_job", "change_operation", "change_setup", "copy_sketch", "drop_case_link", "edit_artwork", "edit_carved_relief", "edit_chamfer", "edit_diffuser", "edit_draft", "edit_edge_profile",
                                                "edit_extrude", "edit_fillet", "edit_hole", "edit_inlay", "edit_mirror",
                                                "edit_push_pull", "edit_shell", "edit_socket", "edit_split", "edit_sweep", "import_board", "mill_board", "place_from_case",
                                                "project_edges", "relink_edge", "reverse_case_link", "start_turning"}));

    for (const auto &[name, view] : core::views()) {
        if (!names_faces_or_edges(schema::definition("view:" + name)))
            continue;
        views_naming.insert(name);
        if (name == "sketch") // gives its attachment as it is written, and its place as the bodies on the screen have it
            EXPECT_FALSE(view.needs_bodies) << name;
        else
            EXPECT_TRUE(view.needs_bodies) << name << " gives faces or edges by name and does not say it needs the bodies";
    }
    EXPECT_EQ(views_naming, (std::set<std::string>{"board_case", "edge_pick", "face_name", "hole_place", "inside_edges", "jobs", "measure", "repair", "sketch", "sketch_face", "sketch_projection"}));

    for (const auto &[name, read] : core::apart_views())
        EXPECT_TRUE(core::views().contains(name)) << name << " is read apart but is no view";
}

// R-HIST-002.C4: the events of a rebuild, with all their fields.
TEST(schema, every_event_of_a_rebuild_fits_and_needs_its_fields) {
    using Kind = eval::Event::Kind;
    std::set<std::string> types;
    for (const auto kind : {Kind::started, Kind::step, Kind::ended, Kind::cancelled}) {
        const auto event = eval::to_json({kind, 3, 7, "extrude-1", "extrude-1", eval::State::not_built, {"extrude-1"}, {"extrude-2"}, 1,
                                          std::chrono::milliseconds(12)});
        EXPECT_EQ(check({json::Array{event}}, "events").value_or(""), "");
        const auto type = "event:" + *event.member("type")->as<std::string>();
        types.insert(type);
        expect_all_needed(event, "event", required(*schema::definition(type)));
    }
    types.insert("event:document_changed");
    // R-FEAT-008: a ghost that is ready, outside the rebuild but among its events.
    const json::Value ready{json::Object{{"schema", json::Value{static_cast<double>(schema::version())}},
                                         {"type", json::Value{std::string("preview_ready")}},
                                         {"number", json::Value{4.0}}}};
    EXPECT_EQ(check({json::Array{ready}}, "events").value_or(""), "");
    expect_all_needed(ready, "event", required(*schema::definition("event:preview_ready")));
    types.insert("event:preview_ready");
    std::set<std::string> in_schema;
    for (const auto &[name, rule] : *schema::published().member("$defs")->as<json::Object>())
        if (name.starts_with("event:"))
            in_schema.insert(name);
    EXPECT_EQ(types, in_schema);
}

TEST(schema, every_event_of_the_document_fits_and_needs_its_fields) {
    std::set<std::string> causes, types;
    for (const auto &set : examples::all()) {
        core::Document document;
        for (const auto &[type, args] : set.commands)
            ASSERT_TRUE(std::holds_alternative<std::uint64_t>(document.execute(commands::make(type, args))));
        for (int i = 0; i < 3; ++i)
            ASSERT_TRUE(document.undo());
        ASSERT_TRUE(document.redo());
        EXPECT_EQ(check({document.events()}, "events").value_or(""), "");

        for (const auto &event : document.events()) {
            causes.insert(*event.member("cause")->as<std::string>());
            const auto type = *event.member("type")->as<std::string>();
            types.insert("event:" + type);
            expect_all_needed(event, "event", required(*schema::definition("event:" + type)));
            for (const auto *step : {"undo", "redo"})
                if (event.member(step))
                    expect_all_needed(event, "event", {"command", "name"}, step);
        }
    }
    EXPECT_EQ(causes, (std::set<std::string>{"opened", "command", "undo", "redo"}));
    EXPECT_EQ(types, (std::set<std::string>{"event:document_changed"}));
    EXPECT_TRUE(check(parse(R"([{"schema":1}])"), "events"));
}

TEST(schema, checks_every_keyword) {
    const struct {
        const char *rule, *good, *bad;
    } cases[] = {
        {R"({"type":"object"})", "{}", "[]"},
        {R"({"type":"null"})", "null", "0"},
        {R"({"type":"array"})", "[]", "{}"},
        {R"({"type":"string"})", R"("a")", "1"},
        {R"({"type":"number"})", "1.5", "true"},
        {R"({"type":"integer"})", "2", "1.5"},
        {R"({"type":"boolean"})", "true", "1"},
        {R"({"const":1})", "1", "2"},
        {R"({"const":"a"})", R"("a")", "1"},
        {R"({"enum":["a",2]})", "2", R"("b")"},
        {R"({"minLength":2})", R"("ab")", "\"\xC3\xA4\""},
        {R"({"minimum":1})", "1", "0.9"},
        {R"({"exclusiveMinimum":1})", "1.1", "1"},
        {R"({"exclusiveMaximum":1})", "0.9", "1"},
        {R"({"maximum":1})", "1", "1.1"},
        {R"({"minProperties":1})", R"({"a":1})", "{}"},
        {R"({"required":["a"]})", R"({"a":1})", R"({"b":1})"},
        {R"({"properties":{"a":{"type":"number"}}})", R"({"b":"x"})", R"({"a":"x"})"},
        {R"({"properties":{"a":{}},"additionalProperties":false})", R"({"a":1})", R"({"b":1})"},
        {R"({"items":{"type":"number"}})", "[1,2]", R"([1,"a"])"},
        {R"({"allOf":[{"minimum":1},{"maximum":2}]})", "1", "3"},
        {R"({"oneOf":[{"minimum":1},{"maximum":2}]})", "3", "1.5"},
        {R"({"oneOf":[{"const":1},{"const":2}]})", "2", "3"},
        {R"({"$ref":"#/$defs/length"})", "2", "0"},
    };
    for (const auto &c : cases) {
        EXPECT_EQ(schema::check(parse(c.good), parse(c.rule)).value_or(""), "") << c.rule;
        EXPECT_TRUE(schema::check(parse(c.bad), parse(c.rule))) << c.rule;
    }
    EXPECT_THROW(schema::check({}, parse(R"({"pattern":"a"})")), std::logic_error);
    EXPECT_THROW(schema::check({}, parse(R"({"$ref":"#/$defs/nothing"})")), std::logic_error);
}
