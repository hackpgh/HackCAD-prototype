// The tutorial engine (R-APP-021) and the tutorials that ship (R-APP-022): conditions on the document, files that cannot be used, and
// each built-in tutorial done by the commands with which a skipped step is done. tests/shell/tutorials_test.cpp plays them by hand.
#include "core/bodies.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/kernel/measure.h"
#include "core/tutorials.h"

#include <cstddef>
#include <fstream>
#include <iterator>
#include <numbers>
#include <set>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"

namespace {

constexpr auto SIDE = R"({"feature":"@block","path":"@block/@base.bottom/side+@block/@base.right/side"})";

/** A file with the three steps of R-APP-021 TC-1: a square of 40 mm, 10 mm high, with one edge rounded by 2 mm. */
std::string three_steps(const std::string &control = "extrude", const std::string &condition = "feature") {
    const auto step = [](const std::string &pointed, const std::string &until, const std::string &commands) {
        return R"({"text":"Do it","why":"Because","do":[{"text":"Press it","control":")" + pointed + R"("}],"until":[)" + until + R"(],"commands":[)" +
               commands + "]}";
    };
    return R"({"format":1,"id":"three","type":"print3d","name":"Three","make":"Make it","finished":"Made","picture":"part-stand","minutes":3,"steps":[)" +
           step("sketch", R"({"feature":"sketch","as":"base"},{"rectangle":[40,40],"in":"@base"})",
                R"({"type":"add_sketch","args":{"part":"part-1","attachment":{"plane":"top"},"entities":[],"constraints":[]}},)"
                R"({"type":"draw_shape","args":{"feature":"@base","shape":"rectangle","points":[[0,0],[30,30]],"values":[40,40],"automatic":true}})") +
           "," +
           step(control, "{\"" + condition + R"(":"extrude","as":"block","of":{"sketch":"@base"},"with":{"distance":[10]},)"
                         R"("fix":{"type":"edit_extrude","args":{"feature":"@near","distance":10}}})",
                R"({"type":"add_extrude","args":{"part":"part-1","sketch":"@base","regions":["@base.region"],"distance":10}})") +
           "," +
           step("edges", R"({"feature":"fillet","with":{"sizeA":[2]}})",
                std::string(R"({"type":"add_fillet","args":{"part":"part-1","groups":[{"letter":"A","edges":[)") + SIDE + R"(]}],"sizeA":2}})") +
           "]}";
}

core::Tutorial tutorial_from(const std::string &text) {
    auto one = core::read_tutorial(text);
    if (const auto *refusal = std::get_if<core::Refusal>(&one)) {
        ADD_FAILURE() << refusal->reason;
        return {};
    }
    return std::get<core::Tutorial>(std::move(one));
}

std::size_t number(const json::Object &progress, const char *name) { return static_cast<std::size_t>(*progress.at(name).as<double>()); }

/** A document with one part, and a tutorial that is done in it. */
struct Learner : commands::Work {
    core::Tutorial tutorial;
    core::TutorialMarks marks;

    explicit Learner(core::Tutorial its) : tutorial(std::move(its)) { good(commands::part("Part 1")); }

    json::Object progress() const { return core::progress_of(tutorial, model(), marks); }
    std::size_t current() const { return number(progress(), "current"); }
    std::vector<json::Value> commands_of(std::size_t step) const {
        return *progress().at("steps").as<json::Array>()->at(step - 1).member("commands")->as<json::Array>();
    }
    /** Does a step as Skip step does: its commands, each read again after the one before. */
    void do_step(std::size_t step) {
        const auto count = commands_of(step).size();
        for (std::size_t i = 0; i < count; ++i) {
            const auto command = commands_of(step).at(i);
            good(commands::make(*command.member("type")->as<std::string>(), json::write(*command.member("args"))));
        }
        if (count == 0)
            marks.skipped.insert(step);
    }
};

std::string refusal_of(const std::string &text) {
    const auto one = core::read_tutorial(text);
    const auto *refusal = std::get_if<core::Refusal>(&one);
    return refusal ? refusal->reason : "";
}

constexpr double IN3 = 25.4 * 25.4 * 25.4;

double volume(const core::Model &model, const std::string &body) {
    const auto shape = core::shape(model, body);
    EXPECT_TRUE(shape && *shape) << body << ": " << (shape && !*shape ? shape->failure().reason : "not there");
    const auto measures = shape && *shape ? kernel::measure(**shape) : kernel::Result<kernel::Measures>(kernel::Measures{});
    return measures ? measures->volume : 0;
}

/** Every text of a tutorial that a member reads: the strings under these names, wherever they stand in the file. */
void add_texts(const json::Value &value, std::set<std::string> &texts) {
    if (const auto *list = value.as<json::Array>())
        for (const auto &one : *list)
            add_texts(one, texts);
    if (const auto *fields = value.as<json::Object>())
        for (const auto &[name, field] : *fields) {
            const bool read = name == "text" || name == "why" || name == "name" || name == "make" || name == "finished";
            if (const auto *text = field.as<std::string>(); text && read)
                texts.insert(*text);
            add_texts(field, texts);
        }
}

} // namespace

// R-APP-021 TC-1: steps are done by what the document has, open again after an undo, and done again after a redo.
TEST(tutorials, conditions_follow_the_document) {
    Learner work(tutorial_from(three_steps()));
    EXPECT_EQ(work.current(), 1u);
    work.do_step(1);
    EXPECT_EQ(work.current(), 2u);
    work.do_step(2);
    EXPECT_EQ(work.current(), 3u);
    EXPECT_TRUE(work.document.undo());
    EXPECT_EQ(work.current(), 2u);
    EXPECT_TRUE(work.document.redo());
    EXPECT_EQ(work.current(), 3u);
    work.do_step(3);
    EXPECT_EQ(work.current(), 0u) << "0 when all are done";
}

// R-APP-021 C2: another way to the same thing counts, and a wrong size is corrected in the feature that is there, not made twice.
TEST(tutorials, any_way_counts) {
    Learner work(tutorial_from(three_steps()));
    work.do_step(1);
    EXPECT_EQ(number(work.progress(), "holds"), 0u);
    work.good(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":7})"));
    EXPECT_EQ(work.current(), 2u);
    ASSERT_EQ(work.commands_of(2).size(), 1u);
    EXPECT_EQ(*work.commands_of(2).front().member("type")->as<std::string>(), "edit_extrude");
    work.good(commands::distance("extrude-1", 10));
    EXPECT_EQ(work.current(), 3u);
}

// R-APP-021 TC-4: a control or a condition that is not known refuses the file, with the number of the step and the name.
TEST(tutorials, a_file_with_a_fault_is_refused) {
    const auto button = refusal_of(three_steps("no_such_button"));
    EXPECT_NE(button.find("step 2"), std::string::npos) << button;
    EXPECT_NE(button.find("no_such_button"), std::string::npos) << button;
    const auto condition = refusal_of(three_steps("extrude", "foo"));
    EXPECT_NE(condition.find("step 2"), std::string::npos) << condition;
    EXPECT_NE(condition.find("foo"), std::string::npos) << condition;
    EXPECT_EQ(refusal_of("[1"), "The tutorial is not JSON.");
    EXPECT_NE(refusal_of(R"({"id":"x"})").find("`type`"), std::string::npos);
}

// R-APP-022 C1, C2: one for each type, short, with a sketch, a push-pull and a change of a value, and a file at the end.
TEST(tutorials, one_for_each_type) {
    std::set<std::string> types;
    for (const auto &one : core::tutorials()) {
        types.insert(one.type);
        EXPECT_LE(one.steps().size(), 12u) << one.id;
        std::set<std::string> kinds, made;
        for (const auto &step : one.steps())
            for (const auto &condition : *step.member("until")->as<json::Array>()) {
                if (const auto *feature = condition.member("feature"))
                    kinds.insert(*feature->as<std::string>());
                if (const auto *files = condition.member("made"))
                    for (const auto &kind : *files->as<json::Array>())
                        made.insert(*kind.as<std::string>());
            }
        for (const auto *kind : {"sketch", "extrude", "push_pull"})
            EXPECT_TRUE(kinds.contains(kind)) << one.id << " has no " << kind;
        EXPECT_FALSE(made.empty()) << one.id;
        EXPECT_NE(one.steps().back().member("until")->as<json::Array>()->front().member("made"), nullptr) << one.id;
    }
    EXPECT_EQ(types, (std::set<std::string>{"electronics", "machining", "print3d", "woodworking"}));
    EXPECT_EQ(core::tutorials().size(), 4u) << "a file that cannot be read is missing here";
}

// R-APP-021 C1, R-APP-027 C1: whoever translates the program finds every text of the tutorials in its translation file.
TEST(tutorials, all_texts_can_be_translated) {
    std::ifstream file(HACKCAD_DATA "/../translations/hackcad_en.ts");
    const std::string known{std::istreambuf_iterator<char>(file), {}};
    ASSERT_FALSE(known.empty());
    std::set<std::string> texts;
    for (const auto &one : core::tutorials())
        add_texts(json::Value{one.source}, texts);
    EXPECT_GT(texts.size(), 100u);
    for (const auto &text : texts) {
        std::string written;
        for (const char c : text)
            written += c == '\'' ? "&apos;" : c == '&' ? "&amp;" : std::string(1, c);
        EXPECT_NE(known.find("<source>" + written + "</source>"), std::string::npos) << text << "\nBuild the target hackcad_translations.";
    }
}

// R-APP-021 C5, V1: each step can be done by its commands, one after the other, and every part of the model can be computed.
TEST(tutorials, every_step_can_be_skipped) {
    for (const auto &one : core::tutorials()) {
        SCOPED_TRACE(one.id);
        Learner work(one);
        for (std::size_t step = 1; step <= one.steps().size(); ++step) {
            EXPECT_EQ(work.current(), step);
            work.do_step(step);
        }
        EXPECT_EQ(work.current(), 0u);
        const auto made = volume(work.model(), "extrude-1");
        if (one.id == "phone-stand") // 80 x 60 x 30, less the slot, with the front pulled out and the rounded edge gone
            EXPECT_NEAR(made, 144000 - 80 * 12 * 15 + 80 * 10 * 30 - (9 - std::numbers::pi * 9 / 4) * 80, 1);
        if (one.id == "shelf") { // two boards
            EXPECT_NEAR(made, 24 * 8 * 1 * IN3, 1);
            EXPECT_NEAR(volume(work.model(), "extrude-2"), 22 * 1 * 6 * IN3, 1);
        }
        if (one.id == "esp32-case") // 64 x 38 x 22, less the hollow, less the opening through the wall of 2
            EXPECT_NEAR(made, 64 * 38 * 22 - 60 * 34 * 20 - 12 * 8 * 2, 1);
        if (one.id == "drilled-bracket") // the holes are those of a #10 screw
            EXPECT_NEAR(made, (4 * 2 * 0.375 + 3 * 0.25 * 2.5 - 2 * std::numbers::pi / 4 * 0.221 * 0.221 * 0.375) * IN3, 1);
    }
}
