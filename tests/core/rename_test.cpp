// Names of parts, sketches and steps that the core refuses or tidies (R-APP-028 C5, C7).
#include "document_work.h"

#include <string>

#include <gtest/gtest.h>

using namespace document_work;

namespace {

// Part 1 with Sketch 1, Extrude 1 and Sketch 2; Part 2 with Sketch 3.
void build(Document &document) {
    run(document, commands::part("Part 1"));
    run(document, commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
    run(document, commands::extrude("part-1", 40, 20, 10));
    run(document, commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
    run(document, commands::part("Part 2"));
    run(document, commands::make("add_sketch", R"({"part":"part-2","entities":[],"constraints":[]})"));
}

std::string feature(const std::string &id, const std::string &name) {
    return commands::make("rename_feature", R"({"feature":")" + id + R"(","name":")" + name + "\"}");
}
std::string part(const std::string &id, const std::string &name) {
    return commands::make("rename_part", R"({"part":")" + id + R"(","name":")" + name + "\"}");
}

} // namespace

// R-APP-028 C5: an empty name, or one that another part, sketch or step has, leaves the project as it was.
TEST(rename, refuses_empty_and_taken_names) {
    Document document;
    build(document);
    const auto before = text(document);
    const auto revision = document.revision();
    EXPECT_EQ(refusal(document, feature("sketch-2", "   ")), "A name can't be empty");
    EXPECT_EQ(refusal(document, part("part-2", " \\t")), "A name can't be empty");
    EXPECT_EQ(refusal(document, feature("sketch-2", "sketch 1 ")), "Another sketch is called Sketch 1");
    EXPECT_EQ(refusal(document, feature("sketch-2", "EXTRUDE 1")), "Another step is called Extrude 1");
    EXPECT_EQ(refusal(document, feature("sketch-2", "Sketch 3")), "Another sketch is called Sketch 3"); // in another part
    EXPECT_EQ(refusal(document, part("part-2", "PART 1")), "Another part is called Part 1");
    EXPECT_EQ(text(document), before);
    EXPECT_EQ(document.revision(), revision);
}

// R-APP-028 C5, C7: parts and steps have separate names; a name keeps no spaces at its ends; its own name in another case is fine.
TEST(rename, takes_free_names_without_their_spaces) {
    Document document;
    build(document);
    run(document, feature("sketch-2", "  Hinge  "));
    run(document, part("part-2", "Sketch 1"));
    run(document, feature("sketch-1", "SKETCH 1"));
    const auto model = document.snapshot();
    EXPECT_EQ(model->parts[0]->features[2]->name, "Hinge");
    EXPECT_EQ(model->parts[1]->name, "Sketch 1");
    EXPECT_EQ(model->parts[0]->features[0]->name, "SKETCH 1");
    EXPECT_TRUE(document.undo());
    EXPECT_EQ(document.snapshot()->parts[0]->features[0]->name, "Sketch 1");
}
