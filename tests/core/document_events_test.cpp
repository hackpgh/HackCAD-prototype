// The document store: the events of commands, of undo and of redo, and previews that leave none (R-APP-001).

#include "core/document.h"

#include "core/json.h"
#include "core/model.h"

#include <memory>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "commands.h"
#include "document_work.h"

using core::Document;
using document_work::build_base;
using document_work::ids;
using document_work::member;
using document_work::refusal;
using document_work::run;
using document_work::text;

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
