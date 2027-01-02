// The photo that a board was traced on, which stays out of the project unless the member asks to keep it (R-ELEC-039 C6), and the change
// between measured holes and holes in a rectangle that tracing a board again needs.
#include <string>

#include <gtest/gtest.h>

#include "core/electronics/modules.h"
#include "core/library/publish.h"
#include "core/model.h"
#include "core/project_commands.h"
#include "insert_work.h"

namespace {

using namespace insert_work;

const std::string IMAGE = "/9j/4AAQSkZJRgABAQ==";
const std::string TRACE = R"({"ruler":{"from":{"x":1,"y":2},"to":{"x":101,"y":2},"length":50},"trueLength":100})";

std::string traced(const std::string &more = "", const std::string &image = IMAGE) {
    return commands::make("add_reference_board", R"({"length":100,"width":70,"holes":[{"x":4,"y":4,"diameter":3.2}])" + more + R"(,"photo":{"image":")" + image + R"(","trace":)" + TRACE + "}}");
}
std::string edited(const std::string &more) { return commands::make("edit_reference_board", R"({"feature":"reference_board-1",)" + more + "}"); }

std::string file_of(const core::Model &model) { return json::write(core::to_json(model)); }
bool keeps(const Work &work) { return file_of(work.model()).find(IMAGE) != std::string::npos; }
const json::Object &params(const Work &work) { return core::attach::feature_of(work.model(), "reference_board-1")->params; }

} // namespace

// R-ELEC-039.C6
TEST(library_board_photo, is_kept_only_when_it_is_given_and_goes_when_it_is_taken_out) {
    Work work;
    work.good(traced());
    EXPECT_TRUE(keeps(work));
    EXPECT_EQ(json::write(*params(work).at("photo").member("trace")), json::write(*json::parse(TRACE)));
    EXPECT_FALSE(params(work).at("photo").member("image")); // the step has the trace, and the picture is kept once beside the steps
    ASSERT_TRUE(work.document.undo());
    EXPECT_FALSE(keeps(work));
    ASSERT_TRUE(work.document.redo());
    EXPECT_TRUE(keeps(work));

    work.good(edited(R"("length":101)"));
    EXPECT_TRUE(keeps(work)); // another change leaves it alone
    work.good(edited(R"("withoutPhoto":true)"));
    EXPECT_FALSE(keeps(work));
    EXPECT_FALSE(params(work).contains("photo"));
    EXPECT_FALSE(params(work).contains("withoutPhoto"));
    work.good(edited(R"("photo":{"image":")" + IMAGE + R"(","trace":{}})"));
    EXPECT_TRUE(keeps(work));
}

TEST(library_board_photo, is_read_back_from_the_file) {
    Work work;
    work.good(traced());
    const auto read = core::from_json(*json::parse(file_of(work.model())));
    const auto *model = std::get_if<core::Model>(&read);
    ASSERT_TRUE(model);
    const auto &photo = core::attach::feature_of(*model, "reference_board-1")->params.at("photo");
    EXPECT_EQ(*model->geometry.at(*photo.member("data")->as<std::string>()), IMAGE);
}

TEST(library_board_photo, is_refused_when_it_is_not_a_picture_of_ours) {
    Work work;
    EXPECT_EQ(work.run(traced("", "R0lGODlhAQABAAAAACw=")), "The photo is not a JPEG or PNG picture.");
    EXPECT_EQ(work.run(traced("", "/9j/" + std::string(24'000'000, 'A'))), "The photo is too large to keep in the project.");
    EXPECT_TRUE(work.model().parts.empty());
}

TEST(library_board_photo, does_not_go_along_with_a_published_part) {
    Work work;
    work.good(traced());
    const auto made = library::template_of(work.model(), {.part = work.model().parts.front()->id, .name = "My board", .shelf = "boards", .tags = {}, .source = "Measured by me", .settings = {}, .sizes = {}});
    const auto *file = std::get_if<std::string>(&made);
    ASSERT_TRUE(file) << std::get<core::Refusal>(made).reason;
    EXPECT_EQ(file->find(IMAGE), std::string::npos);
    EXPECT_EQ(file->find("\"photo\""), std::string::npos);
    EXPECT_TRUE(keeps(work)); // the project still has it
}

// R-ELEC-039.C3
TEST(library_board_photo, holes_are_measured_or_in_a_rectangle_and_not_both) {
    Work work;
    work.good(traced());
    const auto holes = [&] { return core::electronics::module_of(work.model(), *core::attach::feature_of(work.model(), "reference_board-1"))->holes.size(); };
    EXPECT_EQ(holes(), 1U);
    work.good(edited(R"("hole":3,"across":90,"along":60)"));
    EXPECT_EQ(holes(), 4U);
    work.good(edited(R"("holes":[{"x":10,"y":10,"diameter":3},{"x":20,"y":20,"diameter":3}])"));
    EXPECT_EQ(holes(), 2U);
    work.good(edited(R"("holes":[])"));
    EXPECT_EQ(holes(), 0U);
}
