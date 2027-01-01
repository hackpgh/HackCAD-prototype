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

namespace {

/** Keeps what the document is after a command of `type`: a new undo step, or more of the last one (Applied::follows). */
void keep(std::vector<std::string> &texts, const Document &document, const std::string &type) {
    if (type == "add_automatic_mates" || type == "settle_mates" || type == "settle_case_links")
        texts.pop_back();
    texts.push_back(text(document));
}

} // namespace

// R-APP-002 TC-1: 500 changes, and some more so that the changes of every module that wait for a step get one. When a new command finds none,
// make this larger.
constexpr std::size_t STEPS = 660;
TEST(document, five_hundred_mixed_changes_there_and_back) {
    walks::Walker walker(walks::all(), 1);
    Document document;
    std::vector<std::string> texts{text(document)};
    for (std::size_t number = 1; number <= STEPS; ++number) {
        const auto model = document.snapshot();
        const auto command = walker.next(*model, number);
        run(document, command);
        keep(texts, document, *json::parse(command)->member("type")->as<std::string>());
    }
    const auto &types = walker.types();
    for (const auto &module : core::modules())
        for (const auto &command : module.commands)
            EXPECT_TRUE(types.count(command.name)) << "the walk of the module " << module.name << " leaves out the command " << command.name;
    EXPECT_EQ(document.log().size(), STEPS);

    const auto steps = texts.size() - 1;
    for (std::size_t i = steps; i-- > 0;) {
        ASSERT_TRUE(document.undo());
        ASSERT_EQ(text(document), texts[i]) << "after undoing command " << i + 1;
    }
    const auto revision = document.revision();
    EXPECT_FALSE(document.undo());
    EXPECT_EQ(text(document), texts[0]);
    EXPECT_EQ(document.revision(), revision);
    for (std::size_t i = 1; i <= steps; ++i) {
        ASSERT_TRUE(document.redo());
        ASSERT_EQ(text(document), texts[i]) << "after redoing command " << i;
    }
    EXPECT_FALSE(document.redo());
    EXPECT_EQ(text(document), texts[steps]);

    Document replayed; // R-APP-001 V1, with all command types
    for (const auto &entry : document.log())
        run(replayed, entry);
    EXPECT_EQ(text(replayed), texts[steps]);
}

// The examples of every module (tests/core/examples/), each set in a new document, undone to the start, redone and replayed: a new
// command goes there and back as soon as it has its example, before the random walk above has a change that makes it.
TEST(document, every_example_there_and_back) {
    for (const auto &set : examples::all()) {
        Document document;
        std::vector<std::string> texts{text(document)};
        for (const auto &[type, args] : set.commands) {
            run(document, commands::make(type, args));
            keep(texts, document, type);
        }
        for (std::size_t i = texts.size() - 1; i-- > 0;) {
            ASSERT_TRUE(document.undo()) << set.module;
            ASSERT_EQ(text(document), texts[i]) << set.module << ": after undoing step " << i + 1;
        }
        EXPECT_FALSE(document.undo()) << set.module;
        for (std::size_t i = 1; i < texts.size(); ++i) {
            ASSERT_TRUE(document.redo()) << set.module;
            ASSERT_EQ(text(document), texts[i]) << set.module << ": after redoing step " << i;
        }
        EXPECT_FALSE(document.redo()) << set.module;

        Document replayed;
        for (const auto &entry : document.log())
            run(replayed, entry);
        EXPECT_EQ(text(replayed), texts.back()) << set.module;
    }
}
