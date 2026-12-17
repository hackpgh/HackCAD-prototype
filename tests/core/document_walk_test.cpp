// The document store: every command there and back, in a random walk through all of them and in the examples of each module
// (R-APP-001, R-APP-002). The walk takes its changes from tests/core/walks/, one file per module of the core.
#include "core/commands.h"
#include "core/modules.h"
#include "core/document.h"

#include <cstddef>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "document_work.h"
#include "examples/all.h"
#include "walks/all.h"

using core::Document;
using document_work::run;
using document_work::text;

// R-APP-002 TC-1
TEST(document, five_hundred_mixed_changes_there_and_back) {
    walks::Walker walker(walks::all(), 1);
    Document document;
    std::vector<std::string> texts{text(document)};
    while (texts.size() <= 500) {
        const auto model = document.snapshot();
        run(document, walker.next(*model, texts.size()));
        texts.push_back(text(document));
    }
    const auto &types = walker.types();
    for (const auto &module : core::modules())
        for (const auto &command : module.commands)
            EXPECT_TRUE(types.count(command.name)) << "the walk of the module " << module.name << " leaves out the command " << command.name;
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

// The examples of every module (tests/core/examples/), each set in a new document, undone to the start, redone and replayed: a new
// command goes there and back as soon as it has its example, before the random walk above has a change that makes it.
TEST(document, every_example_there_and_back) {
    for (const auto &set : examples::all()) {
        Document document;
        std::vector<std::string> texts{text(document)};
        for (const auto &[type, args] : set.commands) {
            run(document, commands::make(type, args));
            texts.push_back(text(document));
        }
        for (std::size_t i = texts.size() - 1; i-- > 0;) {
            ASSERT_TRUE(document.undo()) << set.module;
            ASSERT_EQ(text(document), texts[i]) << set.module << ": after undoing " << set.commands[i].first;
        }
        EXPECT_FALSE(document.undo()) << set.module;
        for (std::size_t i = 1; i < texts.size(); ++i) {
            ASSERT_TRUE(document.redo()) << set.module;
            ASSERT_EQ(text(document), texts[i]) << set.module << ": after redoing " << set.commands[i - 1].first;
        }
        EXPECT_FALSE(document.redo()) << set.module;

        Document replayed;
        for (const auto &entry : document.log())
            run(replayed, entry);
        EXPECT_EQ(text(replayed), texts.back()) << set.module;
    }
}
