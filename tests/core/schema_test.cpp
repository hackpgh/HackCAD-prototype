// The published schema, and every message against it (R-APP-003 TC-2).
#include "core/schema.h"

#include "core/document.h"
#include "core/eval/views.h"
#include "hackcad/hc_api.h"

#include <chrono>
#include <fstream>
#include <iterator>
#include <set>
#include <stdexcept>

#include <gtest/gtest.h>

#include "commands.h"

namespace {

// One command of every type, in an order in which they can be run.
const std::pair<std::string, std::string> EXAMPLES[] = {
    {"create_part", R"({"name":"Box"})"},
    {"add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":10})"},
    {"add_sketch", R"({"part":"part-1","entities":[{"id":"point-1","kind":"point","position":[0,0]}],"constraints":[]})"},
    {"add_plane", R"({"part":"part-1","base":"top","offset":25})"},
    {"attach_sketch", R"({"feature":"sketch-1","attachment":{"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}}})"},
    {"drag_sketch", R"({"feature":"sketch-1","entity":"point-1","to":[1,2]})"},
    {"draw_shape", R"({"feature":"sketch-1","shape":"line","points":[[5,5],[25,15]],"values":[null],"automatic":false,"reach":1})"},
    {"add_rule", R"({"feature":"sketch-1","type":"length","items":[{"entity":"line-2"}],"value":25})"},
    {"change_rule", R"({"feature":"sketch-1","rule":"c-1","value":30})"},
    {"place_label", R"({"feature":"sketch-1","rule":"c-1","at":[4,-12]})"},
    {"lock_position", R"({"feature":"sketch-1","items":[{"entity":"line-2"}]})"},
    {"hide_rules", R"({"feature":"sketch-1","rules":["c-1"],"hidden":true})"},
    {"remove_rules", R"({"feature":"sketch-1","rules":["c-1"]})"},
    {"set_construction", R"({"feature":"sketch-1","entities":["line-2"],"construction":true})"},
    {"edit_sketch", R"({"feature":"sketch-1","tool":"offset","entities":["line-2"],"points":[[0,20]],"size":3,"reach":1})"},
    {"project_edges", R"({"feature":"sketch-1","edges":[{"feature":"extrude-1","path":"extrude-1/line-1/side+extrude-1/region(line-1,line-2,line-3,line-4)/end"}]})"},
    {"relink_edge", R"({"feature":"sketch-1","entity":"line-4","edge":{"feature":"extrude-1","path":"extrude-1/line-3/side+extrude-1/region(line-1,line-2,line-3,line-4)/end"}})"},
    {"break_link", R"({"feature":"sketch-1","entities":["line-4"]})"},
    {"draw_shape", R"({"feature":"sketch-1","shape":"circle","points":[[50,50],[60,50]],"values":[20],"automatic":false})"},
    {"restate_rule", R"({"feature":"sketch-1","rule":"c-6","type":"radius"})"},
    {"edit_extrude", R"({"feature":"extrude-1","distance":12})"},
    {"add_parameter", R"({"name":"wall","formula":"2 mm"})"},
    {"edit_parameter", R"({"parameter":"parameter-1","formula":"3 mm"})"},
    {"rename_parameter", R"({"parameter":"parameter-1","name":"shell_t"})"},
    {"arrange_parameters", R"({"parameters":["parameter-1"],"group":"Bin","before":""})"},
    {"use_parameter", R"({"places":[{"feature":"extrude-1","field":"width"}],"name":"box_w"})"},
    {"move_parameter", R"({"parameter":"parameter-1","part":"part-1"})"},
    {"delete_parameter", R"({"parameter":"parameter-1"})"},
    {"paste_parameters", R"({"text":"{\"hackcadParameters\":1,\"name\":\"Set\",\"needs\":[],\"parameters\":[{\"name\":\"grid\",)"
                         R"(\"formula\":\"42 mm\",\"kind\":\"length\",\"typed\":\"mm\"}]}"})"},
    {"set_printer", R"({"printer":{"id":"P1","name":"P1","values":{"slip":0.2}}})"},
    {"set_stock", R"({"part":"part-1","stock":{"id":"ply","name":"Plywood","values":{"thickness":18}}})"},
    {"rename_feature", R"({"feature":"extrude-1","name":"Plate"})"},
    {"rename_part", R"({"part":"part-1","name":"Base"})"},
    {"set_units", R"({"units":"in_decimals"})"},
    {"set_type", R"({"type":"jewelry","basedOn":"machining","toolSets":["motion"]})"},
    {"delete_feature", R"({"feature":"extrude-1"})"},
    {"delete_part", R"({"part":"part-1"})"},
};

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
    core::Document document;
    for (const auto &[type, args] : EXAMPLES) {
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
    core::Document document;
    for (const auto &[type, args] : EXAMPLES)
        ASSERT_TRUE(std::holds_alternative<std::uint64_t>(document.execute(commands::make(type, args))));
    for (int i = 0; i < 3; ++i)
        ASSERT_TRUE(document.undo());
    ASSERT_TRUE(document.redo());
    EXPECT_EQ(check({document.events()}, "events").value_or(""), "");

    std::set<std::string> causes, types;
    for (const auto &event : document.events()) {
        causes.insert(*event.member("cause")->as<std::string>());
        const auto type = *event.member("type")->as<std::string>();
        types.insert("event:" + type);
        expect_all_needed(event, "event", required(*schema::definition("event:" + type)));
        for (const auto *step : {"undo", "redo"})
            if (event.member(step))
                expect_all_needed(event, "event", {"command", "name"}, step);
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
