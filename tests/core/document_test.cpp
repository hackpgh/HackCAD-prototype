// The document store: commands, log, undo and events (R-APP-001, R-APP-002).
#include "core/document.h"

#include "core/attach/projection.h"
#include "core/files.h"
#include "core/params/parameters.h"

#include <algorithm>
#include <random>
#include <set>

#include <gtest/gtest.h>

#include "commands.h"
#include "temporary.h"

namespace {

using core::Document;

std::string text(const Document &document) {
    return std::string(core::name_of(document.snapshot()->units)) + core::write(*document.snapshot());
}

// Runs a command that must succeed.
void run(Document &document, const std::string &command) {
    const auto result = document.execute(command);
    if (const auto *refusal = std::get_if<core::Refusal>(&result))
        FAIL() << command << ": " << refusal->reason;
}

// The reason why a command was refused; empty when it was not.
std::string refusal(Document &document, const std::string &command) {
    const auto result = document.execute(command);
    const auto *refused = std::get_if<core::Refusal>(&result);
    return refused ? refused->reason : "";
}

// The document of R-APP-001 TC-1.
void build_base(Document &document) {
    run(document, commands::part("Box"));
    run(document, commands::extrude("part-1", 40, 20, 10));
    run(document, commands::make("rename_part", R"({"part":"part-1","name":"Base"})"));
    run(document, commands::distance("extrude-1", 12));
}

// The IDs in one list of an event.
std::string ids(const json::Value &event, const char *list) {
    std::string result;
    for (const auto &entity : *event.member(list)->as<json::Array>())
        result += *entity.member("kind")->as<std::string>() + " " + *entity.member("id")->as<std::string>() + ";";
    return result;
}

std::string member(const json::Value &event, const char *name) { return *event.member(name)->as<std::string>(); }

} // namespace

// R-APP-001 TC-1
TEST(document, a_log_replays_to_the_same_document) {
    Document first, second;
    build_base(first);
    ASSERT_EQ(first.log().size(), 4u);
    std::set<std::string> used;
    for (const auto &entry : first.log()) {
        const auto command = json::parse(entry);
        ASSERT_TRUE(command) << entry;
        EXPECT_EQ(*command->member("schema")->as<double>(), 1);
        EXPECT_FALSE(member(*command, "type").empty());
        EXPECT_TRUE(command->member("args")->as<json::Object>());
        EXPECT_TRUE(used.insert(member(*command, "id")).second) << entry;
        run(second, entry);
    }
    EXPECT_EQ(text(first), text(second));
    EXPECT_EQ(first.log(), second.log());
    EXPECT_EQ(json::write(*json::parse(core::write(*first.snapshot()))),
              R"({"lastNumbers":{"extrude":1,"part":1},"parts":[{"features":[)"
              R"({"id":"extrude-1","name":"Extrude 1","params":{"depth":20,"distance":12,"width":40},)"
              R"("type":"extrude"}],"id":"part-1","name":"Base"}]})");
}

// R-APP-001 TC-2
TEST(document, faulty_commands_change_nothing) {
    Document document;
    build_base(document);
    document.clear_events();
    const auto before = text(document);
    const auto used = member(*json::parse(document.log().front()), "id");
    const struct {
        std::string command;
        const char *named;
    } cases[] = {
        {commands::make("does_not_exist", "{}"), "`type`"},
        {R"({"schema":999,"id":"new","type":"create_part","args":{"name":"Box"}})", "`schema`"},
        {commands::make("add_extrude", R"({"part":"part-1","width":40,"depth":20,"distance":"abc"})"),
         "`args.distance`"},
        {commands::make("add_extrude", R"({"part":"part-1","width":40,"depth":20})"), "`args.distance`"},
        {commands::make("add_extrude", R"({"part":"part-2","width":40,"depth":20,"distance":1})"), "`args.part`"},
        {commands::make("edit_extrude", R"({"feature":"extrude-1"})"), "`args`"},
        {commands::distance("extrude-2", 5), "`args.feature`"},
        {commands::make("rename_part", R"({"part":"part-1","name":""})"), "`args.name`"},
        {commands::make("delete_feature", R"({"feature":"part-1"})"), "`args.feature`"},
        {R"({"schema":1,"id":")" + used + R"(","type":"create_part","args":{"name":"Box"}})", "`id`"},
        {R"({"schema":1,"id":"new","type":"create_part","args":{"name":"Box"},"grup":"x"})", "`grup`"},
        {"{", "JSON"},
    };
    for (const auto &c : cases) {
        EXPECT_NE(refusal(document, c.command).find(c.named), std::string::npos)
            << c.command << ": " << refusal(document, c.command);
        EXPECT_TRUE(std::holds_alternative<core::Refusal>(document.preview(c.command)));
        EXPECT_EQ(text(document), before);
        EXPECT_EQ(document.log().size(), 4u);
        EXPECT_EQ(document.revision(), 4u);
        EXPECT_TRUE(document.events().empty());
    }
    EXPECT_TRUE(document.undo());
}

// R-APP-001 TC-3
TEST(document, events_name_what_changed_and_previews_leave_no_trace) {
    Document document;
    run(document, commands::part("Box"));
    run(document, commands::extrude("part-1", 40, 20, 10));
    document.clear_events();
    const auto log = document.log();
    const auto before = text(document);
    for (const int distance : {15, 16, 17}) {
        const auto seen = document.preview(commands::distance("extrude-1", distance));
        const auto *model = std::get_if<std::shared_ptr<const core::Model>>(&seen);
        ASSERT_TRUE(model);
        EXPECT_EQ(*(*model)->parts[0]->features[0]->params.at("distance").as<double>(), distance);
    }
    // The core knows no selection and no camera: there is no command that could log one.
    EXPECT_NE(refusal(document, commands::make("select", R"({"part":"part-1"})")), "");
    EXPECT_EQ(document.log(), log);
    EXPECT_EQ(text(document), before);
    EXPECT_TRUE(document.events().empty());

    run(document, commands::distance("extrude-1", 17));
    EXPECT_EQ(document.log().size(), log.size() + 1);
    ASSERT_EQ(document.events().size(), 1u);
    const auto &event = document.events()[0];
    EXPECT_EQ(ids(event, "added"), "");
    EXPECT_EQ(ids(event, "changed"), "feature extrude-1;");
    EXPECT_EQ(ids(event, "removed"), "");
    EXPECT_EQ(*event.member("revision")->as<double>(), 3);
    EXPECT_EQ(member(event, "cause"), "command");
    EXPECT_EQ(member(*event.member("undo"), "command"), "edit_extrude");
    EXPECT_EQ(member(*event.member("undo"), "name"), "Extrude 1");
    EXPECT_FALSE(event.member("redo"));
}

TEST(document, undo_and_redo_give_events_too) {
    Document document;
    build_base(document);
    run(document, commands::make("delete_part", R"({"part":"part-1"})"));
    document.undo();
    document.redo();
    document.undo();
    document.undo();
    const auto &events = document.events();
    ASSERT_EQ(events.size(), 10u); // `opened`, 5 commands, 4 steps
    EXPECT_EQ(member(events[0], "cause"), "opened");
    EXPECT_EQ(ids(events[1], "added"), "part part-1;");
    EXPECT_EQ(ids(events[2], "added"), "feature extrude-1;");
    EXPECT_EQ(ids(events[2], "changed"), "");
    EXPECT_EQ(ids(events[3], "changed"), "part part-1;");
    EXPECT_EQ(ids(events[5], "removed"), "part part-1;feature extrude-1;");
    EXPECT_EQ(member(events[6], "cause"), "undo");
    EXPECT_EQ(ids(events[6], "added"), "part part-1;feature extrude-1;");
    EXPECT_EQ(member(*events[6].member("redo"), "name"), "Base");
    EXPECT_EQ(member(events[7], "cause"), "redo");
    EXPECT_EQ(ids(events[7], "removed"), "part part-1;feature extrude-1;");
    EXPECT_EQ(ids(events[9], "changed"), "feature extrude-1;");
    EXPECT_EQ(member(*events[9].member("undo"), "command"), "rename_part");
    EXPECT_EQ(member(*events[9].member("redo"), "command"), "edit_extrude");
    EXPECT_EQ(*events[9].member("revision")->as<double>(), 9);
}

namespace {
// The upper face of the first body as an attachment, or a plane when there is none.
std::string top_of_a_body(const core::Model &model) {
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->type == "extrude")
                return R"({"face":{"feature":")" + feature->id + R"(","path":")" + feature->id + R"(/region(line-1,line-2,line-3,line-4)/end"}})";
    return R"({"plane":"front","offset":12})";
}

// What a sketch with line-1 begins with, after the place where the line ends.
const std::string FIRST_RULES[] = {R"(,3]}],"constraints":[]})",
                                   R"(,3]}],"constraints":[{"id":"c-1","type":"horizontal","refs":[{"entity":"line-1"}]}]})",
                                   R"(,3]}],"constraints":[{"id":"c-1","type":"length","refs":[{"entity":"line-1"}],"value":5,"driving":false}]})"};

// Takes the rule away that keeps line-1 level, or hides its mark; gives the line one when it has none. A length that the line has
// measures only from then on, which no other rule stands in the way of.
std::string change_of_rule(const core::Feature &sketch, bool remove) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    if (const auto rules = sketch.params.find("constraints"); rules != sketch.params.end()) {
        for (const auto &rule : *rules->second.as<json::Array>())
            if (*rule.member("type")->as<std::string>() == "horizontal") {
                const auto named = feature + R"(,"rules":[)" + json::write(*rule.member("id")) + "]";
                return remove ? commands::make("remove_rules", named + "}") : commands::make("hide_rules", named + R"(,"hidden":true})");
            } else if (*rule.member("type")->as<std::string>() == "length" && remove) {
                return commands::make("place_label", feature + R"(,"rule":)" + json::write(*rule.member("id")) + R"(,"at":[3,-8]})");
            } else if (*rule.member("type")->as<std::string>() == "length") {
                return commands::make("change_rule", feature + R"(,"rule":)" + json::write(*rule.member("id")) + R"(,"measure":true})");
            }
    }
    return commands::make("add_rule", feature + R"(,"type":"horizontal","items":[{"entity":"line-1"}]})");
}

// Projects an edge of the first body into a sketch; with one in it already, gives that another source or breaks its link.
std::string change_of_projection(const core::Model &model, const core::Feature &sketch, bool breaks) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    const auto drawn = std::get<sketch::Sketch>(sketch::from_json(sketch.params));
    const auto linked = std::find_if(drawn.entities.begin(), drawn.entities.end(), [](const auto &entity) { return entity.source.has_value(); });
    if (linked != drawn.entities.end() && breaks)
        return commands::make("break_link", feature + R"(,"entities":[")" + linked->id + "\"]}");
    const auto plane = core::attach::place_of(model, sketch).face.plane;
    const auto bodies = core::attach::bodies_of(model);
    for (const auto &part : model.parts)
        for (const auto &body : part->features)
            if (body->type == "extrude")
                for (const char *side : {"line-1", "line-2", "line-3", "line-4"}) {
                    const core::attach::Edge edge{body->id, body->id + "/" + side + "/side+" + body->id + "/region(line-1,line-2,line-3,line-4)/end"};
                    const auto named = R"({"feature":")" + edge.feature + R"(","path":")" + edge.path + "\"}";
                    if (linked == drawn.entities.end() && core::attach::project(drawn, plane, {edge}, bodies).index() == 0)
                        return commands::make("project_edges", feature + R"(,"edges":[)" + named + "]}");
                    if (linked != drawn.entities.end() && core::attach::relink(drawn, plane, linked->id, edge, bodies).index() == 0)
                        return commands::make("relink_edge", feature + R"(,"entity":")" + linked->id + R"(","edge":)" + named + "}");
                }
    return commands::make("rename_feature", feature + R"(,"name":"Nothing to project"})");
}

// Says the size of the last circle as its radius or its diameter; draws one when there is none.
std::string change_of_circle(const core::Feature &sketch, const std::string &length) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    if (const auto rules = sketch.params.find("constraints"); rules != sketch.params.end())
        for (const auto &rule : *rules->second.as<json::Array>())
            if (const auto type = *rule.member("type")->as<std::string>(); type == "diameter" || type == "radius")
                return commands::make("restate_rule", feature + R"(,"rule":)" + json::write(*rule.member("id")) + R"(,"type":")" + (type == "radius" ? "diameter" : "radius") + "\"}");
    return commands::make("draw_shape", feature + R"(,"shape":"circle","points":[[0,0],[9,7]],"values":[)" + length + "]}");
}

std::string change_of_sketch(const core::Feature &sketch, std::size_t choice, const std::string &length, bool either, const std::string &top) {
    const auto feature = R"({"feature":")" + sketch.id + "\"";
    switch (choice) {
    case 0: return commands::make("attach_sketch", feature + R"(,"attachment":)" + top + "}"); // a body that later commands change or delete
    case 1: return commands::make("draw_shape", feature + R"(,"shape":"circle","points":[[0,0],[)" + length + ",7]]}");
    case 2: return commands::make("edit_sketch", feature + R"(,"tool":"offset","entities":["line-1"],"size":)" + length + "}");
    case 3: return commands::make("set_construction", feature + R"(,"entities":["line-1"],"construction":)" + (either ? "true}" : "false}"));
    case 4: return commands::make("drag_sketch", feature + R"(,"entity":"line-1","at":"end","to":[)" + length + ",7]}");
    case 5: return commands::make("lock_position", feature + R"(,"items":[{"entity":"line-1"}]})");
    case 6: return change_of_circle(sketch, length);
    default: return change_of_rule(sketch, either);
    }
}
} // namespace

// R-APP-002 TC-1
TEST(document, five_hundred_mixed_changes_there_and_back) {
    std::mt19937 random(1);
    const auto below = [&](std::size_t limit) { return random() % limit; };
    Document document;
    std::vector<std::string> texts{text(document)};
    std::set<std::string> types;
    std::size_t turn = 0; // the changes of sketches take turns: there are too few to leave each kind to chance
    std::vector<std::string> projecting{"project_edges", "relink_edge", "break_link"}; // what is still to come
    while (texts.size() <= 500) {
        const auto model = document.snapshot();
        std::string command = commands::part("Part " + std::to_string(texts.size()));
        if (below(6) == 0) {
            auto all = model->parameters;
            std::erase_if(all, [](const auto &parameter) { return parameter->scope != "document"; });
            const auto name = "p" + std::to_string(texts.size());
            const auto which = all.empty() ? "" : R"({"parameter":")" + all[below(all.size())]->id + "\"";
            switch (all.empty() ? 0 : below(7)) {
            case 0:
                command = commands::make("add_parameter", R"({"name":")" + name + R"(","formula":")" +
                                                              (all.empty() ? "" : all.front()->name + " + ") + "3 mm\"}");
                break;
            case 1:
                command = commands::make("edit_parameter", which + R"(,"formula":")" + std::to_string(1 + below(50)) + " mm\"}");
                break;
            case 2: command = commands::make("rename_parameter", which + R"(,"name":")" + name + "\"}"); break;
            case 3: command = commands::make("delete_parameter", which + R"(,"replacement":{"value":"now"}})"); break;
            case 4:
                command = commands::make("paste_parameters", R"({"text":"{\"hackcadParameters\":1,\"name\":\"S\",\"needs\":[],\"parameters\":[{)"
                                                             R"(\"name\":\")" + name + R"(\",\"formula\":\"4 mm\",\"kind\":\"length\",\"typed\":\"mm\"}]}"})");
                break;
            case 5:
                if (!model->parts.empty() && core::params::uses(*model, all.back()->id).empty())
                    command = commands::make("move_parameter", R"({"parameter":")" + all.back()->id + R"(","part":")" + model->parts.back()->id + "\"}");
                break;
            default:
                if (!model->parts.empty())
                    command = commands::make("add_extrude", R"({"part":")" + model->parts.front()->id + R"(","width":"2 * )" +
                                                                all.back()->name + R"(","depth":7,"distance":3})");
            }
        } else if (!model->parts.empty()) {
            const auto &part = *model->parts[below(model->parts.size())];
            const std::string part_arg = R"({"part":")" + part.id + "\"";
            const std::string name_arg = R"(,"name":"Name )" + std::to_string(below(1000)) + "\"}";
            const auto choice = below(15);
            const std::string length = std::to_string(1 + below(100));
            const std::string source = R"({"id":"x","name":"X","values":{"slip":)" + length + "}}";
            if (choice == 14)
                command = commands::make("set_stock", part_arg + R"(,"stock":)" + source + "}");
            else if (choice == 13)
                command = commands::make("set_printer", below(3) ? R"({"printer":)" + source + "}" : "{}");
            else if (choice == 12)
                command = commands::make("add_sketch", part_arg + R"(,"entities":[{"id":"line-1","kind":"line","start":[0,0],"end":[)" +
                                                           length +
                                                           FIRST_RULES[below(3)]);
            else if (choice == 10)
                command = commands::make("set_units", below(2) ? R"({"units":"mm"})" : R"({"units":"in_fractions"})");
            else if (choice == 11)
                command = commands::make("set_type", below(2) ? R"({"type":"woodworking","basedOn":"woodworking","toolSets":[]})"
                                                              : R"({"type":"print3d","basedOn":"print3d","toolSets":["motion"]})");
            else if (choice == 9)
                command = commands::make("add_plane", part_arg + R"(,"base":"right","offset":)" + length + "}");
            else if (choice == 0)
                command = commands::make("delete_part", part_arg + "}");
            else if (choice == 1)
                command = commands::make("rename_part", part_arg + name_arg);
            else if (choice < 4)
                command = commands::extrude(part.id, 1 + 0.1 * static_cast<double>(below(1000)), 7, 3);
            else if (choice < 9 && !part.features.empty()) {
                const auto &feature = *part.features[below(part.features.size())];
                const std::string feature_arg = R"({"feature":")" + feature.id + "\"";
                if (choice == 5)
                    command = commands::make("delete_feature", feature_arg + "}");
                else if (choice == 6 || feature.type == "plane")
                    command = commands::make("rename_feature", feature_arg + name_arg);
                else if (feature.type == "sketch")
                    command = change_of_sketch(feature, turn++ % 8, length, below(2) == 0, top_of_a_body(*model));
                else
                    command = commands::distance(feature.id, 1 + 0.001 * static_cast<double>(below(100000)));
            }
        }
        // What chance could leave out comes now and then whatever it says: changes of rules, and sizes that share a parameter.
        if (const auto name = "q" + std::to_string(texts.size()); texts.size() % 50 == 20 && !model->parameters.empty())
            command = commands::make("arrange_parameters", R"({"parameters":[")" + model->parameters.back()->id + R"("],"group":"G","before":""})");
        else if (texts.size() % 25 == 10) {
            for (const auto &part : model->parts)
                for (const auto &feature : part->features)
                    if (feature->type == "sketch")
                        command = change_of_rule(*feature, texts.size() % 2 == 0);
        } else if (texts.size() % 25 == 3) {
            for (const auto &part : model->parts)
                for (const auto &feature : part->features)
                    if (feature->type == "sketch")
                        command = change_of_circle(*feature, "12");
        } else if (texts.size() % 50 == 45)
            for (const auto &part : model->parts)
                for (const auto &feature : part->features)
                    if (feature->type == "extrude")
                        command = commands::make("use_parameter", R"({"places":[{"feature":")" + feature->id + R"(","field":"depth"}],"name":")" + name + "\"}");
        // The first sketch that can be gets an edge, then that another source, and then its link is broken.
        if (const std::string wanted = projecting.empty() ? "" : projecting.front();
            !wanted.empty() && texts.size() > 300 && types.count(*json::parse(command)->member("type")->as<std::string>()))
            for (const auto &part : model->parts)
                for (const auto &feature : part->features)
                    if (feature->type == "sketch" && !projecting.empty() && projecting.front() == wanted) {
                        const auto next = change_of_projection(*model, *feature, wanted == "break_link");
                        if (*json::parse(next)->member("type")->as<std::string>() == wanted) {
                            command = next;
                            projecting.erase(projecting.begin());
                        }
                    }
        types.insert(*json::parse(command)->member("type")->as<std::string>());
        run(document, command);
        texts.push_back(text(document));
    }
    for (const auto &[type, command] : core::builtin_commands())
        EXPECT_TRUE(types.count(type)) << "the random commands leave out " << type;
    EXPECT_EQ(document.log().size(), 500u);

    for (std::size_t i = 500; i-- > 0;) {
        ASSERT_TRUE(document.undo());
        ASSERT_EQ(text(document), texts[i]) << "after undoing command " << i + 1;
    }
    const auto revision = document.revision();
    EXPECT_FALSE(document.undo());
    EXPECT_EQ(text(document), texts[0]);
    EXPECT_EQ(document.revision(), revision);
    for (std::size_t i = 1; i <= 500; ++i) {
        ASSERT_TRUE(document.redo());
        ASSERT_EQ(text(document), texts[i]) << "after redoing command " << i;
    }
    EXPECT_FALSE(document.redo());
    EXPECT_EQ(text(document), texts[500]);

    Document replayed; // R-APP-001 V1, with all command types
    for (const auto &entry : document.log())
        run(replayed, entry);
    EXPECT_EQ(text(replayed), texts[500]);
}

// R-APP-002 TC-2
TEST(document, redo_list_groups_and_saving) {
    Document document;
    run(document, commands::part("A"));
    const auto after_a = text(document);
    run(document, commands::extrude("part-1", 40, 20, 10));
    const auto after_b = text(document);
    for (int i = 1; i <= 30; ++i)
        run(document, commands::distance("extrude-1", 10 + i, "drag"));
    EXPECT_EQ(document.log().size(), 32u);

    ASSERT_TRUE(document.undo());
    EXPECT_EQ(text(document), after_b);

    Temporary folder;
    for (const auto *name : {"autosave.hackcad", "saved.hackcad"})
        EXPECT_FALSE(core::save(core::pack(*document.snapshot(), nullptr), folder.path(name)));
    ASSERT_TRUE(document.redo());
    ASSERT_TRUE(document.undo());

    ASSERT_TRUE(document.undo());
    EXPECT_EQ(text(document), after_a);
    run(document, commands::part("C"));
    EXPECT_FALSE(document.redo());
}

TEST(document, a_group_ends_at_another_command_and_at_undo) {
    Document document;
    run(document, commands::part("A"));
    run(document, commands::extrude("part-1", 1, 1, 1));
    run(document, commands::distance("extrude-1", 2, "g"));
    run(document, commands::distance("extrude-1", 3));
    run(document, commands::distance("extrude-1", 4, "g"));
    run(document, commands::distance("extrude-1", 5, "g"));
    const auto distance = [&] {
        return *document.snapshot()->parts[0]->features[0]->params.at("distance").as<double>();
    };
    document.undo();
    EXPECT_EQ(distance(), 3);
    document.undo();
    EXPECT_EQ(distance(), 2);
    run(document, commands::distance("extrude-1", 6, "g")); // not the same drag any more
    document.undo();
    EXPECT_EQ(distance(), 2);
    document.undo();
    EXPECT_EQ(distance(), 1);
}

// A-DOC-1 K5
TEST(document, ids_are_not_used_again_after_a_deletion) {
    Document document;
    build_base(document);
    run(document, commands::make("delete_part", R"({"part":"part-1"})"));
    run(document, commands::part("Next"));
    run(document, commands::extrude("part-2", 1, 1, 1));
    EXPECT_EQ(document.snapshot()->parts[0]->features[0]->id, "extrude-2");
}

TEST(document, a_snapshot_stays_as_it_is) {
    Document document;
    build_base(document);
    const auto before = document.snapshot();
    const auto said = core::write(*before);
    run(document, commands::distance("extrude-1", 99));
    EXPECT_EQ(core::write(*before), said);
    EXPECT_NE(text(document), said);
}
