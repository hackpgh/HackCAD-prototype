// The document store: its log, refused commands, IDs, snapshots, the redo list and groups (R-APP-001, R-APP-002).

#include "core/document.h"

#include "core/files.h"
#include "core/json.h"

#include <set>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "commands.h"
#include "document_work.h"
#include "temporary.h"

using core::Document;
using document_work::build_base;
using document_work::member;
using document_work::refusal;
using document_work::run;
using document_work::text;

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
