// The published schema, and every message against it (R-APP-003 TC-2).
#include "core/schema.h"

#include "core/document.h"
#include "core/eval/views.h"
#include "core/modules.h"
#include "hackcad/hc_api.h"

#include <chrono>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "examples/all.h"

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
                for (const auto &[type, apply] : module.commands)
                    EXPECT_TRUE(types.contains(type)) << module.name << " has no example of " << type;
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
