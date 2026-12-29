// Faces marked as machined (R-MACH-006): together in one step, on the same face after the part changed, and named when it is gone.
#include "core/files.h"
#include "core/json.h"
#include "core/marks/face_marks.h"
#include "core/session.h"

#include <algorithm>
#include <atomic>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "drawing_parts.h"
#include "eval_fixtures.h"
#include "marked_plate.h"

namespace {

using commands::make;
using namespace marked;
using List = std::vector<std::string>;

struct Plate : commands::Work {
    Plate() {
        for (const auto &command : plate_with_bosses())
            good(command);
    }
    /** The inner face, the tops of the four bosses and the bore. */
    List six() const {
        List all{flat(model(), 30, 30, 20), bore(model())};
        for (const double x : {8.0, 52.0})
            for (const double y : {8.0, 52.0})
                all.push_back(flat(model(), x, y, 25));
        return all;
    }
};

TEST(FaceMarks, markSixFacesInOneStep) { // R-MACH-006 TC-1
    Plate work;
    const auto before = volume(work.model());
    const auto six = work.six();
    work.good(mark(six));
    const List all(6, "Ra 3.2 ok 1");
    EXPECT_EQ(machined(work.model()), all);
    EXPECT_EQ(volume(work.model()), before);
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(machined(work.model()), List{});
    EXPECT_FALSE(work.model().face_marks);
    EXPECT_EQ(volume(work.model()), before);
    ASSERT_TRUE(work.document.redo());
    EXPECT_EQ(machined(work.model()), all);
    EXPECT_EQ(volume(work.model()), before);
    EXPECT_EQ(work.run(mark({six[0]}, R"(,"finish":0)")), "The finish Ra must be more than 0");
    EXPECT_EQ(work.run(mark({six[0]}, R"(,"finish":-1.6)")), "The finish Ra must be more than 0");
    EXPECT_EQ(work.run(mark({})), "Pick the faces that will be machined");
    EXPECT_EQ(machined(work.model()), all);
}

TEST(FaceMarks, noShapeIsWorkedOutWithoutAny) { // the window reads them after every change
    Plate work;
    const auto six = work.six();
    std::atomic<int> built = 0;
    const evals::Probed probe([&built](const eval::Step &) -> std::optional<kernel::Failure> {
        ++built;
        return {};
    });
    work.good(make("edit_extrude", R"({"feature":"extrude-1","width":63.37})")); // a size that no other test builds
    built = 0;
    EXPECT_EQ(machined(work.model()), List{});
    EXPECT_EQ(built, 0);
    work.good(mark({six[0]}));
    EXPECT_EQ(machined(work.model()), List{"Ra 3.2 ok 1"});
    EXPECT_GT(built, 0); // the probe does see it
}

TEST(FaceMarks, changeTheirFinishAndGo) { // C1, C2
    Plate work;
    const auto six = work.six();
    work.good(mark(six));
    work.good(mark({six[1]}, R"(,"finish":0.8)"));
    work.good(mark({six[2]}, R"(,"finish":12.5)")); // a typed one
    auto now = machined(work.model());
    EXPECT_EQ(now, (List{"Ra 3.2 ok 1", "Ra 0.8 ok 1", "Ra 12.5 ok 1", "Ra 3.2 ok 1", "Ra 3.2 ok 1", "Ra 3.2 ok 1"}));
    work.good(make("unmark_machined", R"({"faces":[)" + six[0] + "," + six[1] + "]}"));
    EXPECT_EQ(machined(work.model()).size(), 4U);
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(machined(work.model()), now);
}

TEST(FaceMarks, stayOnTheirFacesThroughChanges) { // R-MACH-006 TC-2
    Plate work;
    work.good(mark(work.six()));
    work.good(make("edit_extrude", R"({"feature":"extrude-1","width":80})"));
    EXPECT_EQ(machined(work.model()), List(6, "Ra 3.2 ok 1"));
    EXPECT_EQ(marks(work.model()).member("notes")->as<json::Array>()->size(), 0U);
    // A slot right across the inner face, beside the bore and the bosses.
    work.good(make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":20},)"
                                     R"("entities":[{"id":"line-1","kind":"line","start":[62,-5],"end":[66,-5]},{"id":"line-2","kind":"line","start":[66,-5],"end":[66,65]},)"
                                     R"({"id":"line-3","kind":"line","start":[66,65],"end":[62,65]},{"id":"line-4","kind":"line","start":[62,65],"end":[62,-5]}],"constraints":[]})"));
    work.good(make("add_extrude", R"({"part":"part-1","sketch":"sketch-5","regions":["line-1+line-2+line-3+line-4"],"operation":"cut","body":"extrude-1","reverse":true,"distance":3})"));
    work.good(make("delete_feature", R"({"feature":"extrude-3"})"));
    const auto now = machined(work.model());
    ASSERT_EQ(now.size(), 6U);
    EXPECT_EQ(now[0], "Ra 3.2 ok 2") << "both halves of the inner face";
    EXPECT_EQ(now[1], "Ra 3.2 ok 1") << "the bore";
    EXPECT_EQ(std::count(now.begin(), now.end(), "Ra 3.2 ok 1"), 4);
    EXPECT_EQ(std::count(now.begin(), now.end(), "Ra 3.2 lost 0"), 1);
    const auto notes = *marks(work.model()).member("notes")->as<json::Array>();
    ASSERT_EQ(notes.size(), 1U);
    EXPECT_NE(notes[0].as<std::string>()->find("is gone"), std::string::npos) << *notes[0].as<std::string>();
    EXPECT_NE(notes[0].as<std::string>()->find("Ra 3.2"), std::string::npos);
    ASSERT_TRUE(work.document.undo());
    EXPECT_EQ(marks(work.model()).member("notes")->as<json::Array>()->size(), 0U);
}

TEST(FaceMarks, areInTheFile) {
    Plate work;
    work.good(mark(work.six()));
    work.good(datum(flat(work.model(), 30, 30, 0)));
    const auto text = core::write(work.model());
    const auto opened = core::open_bytes(core::pack(work.model(), nullptr), "plate.hackcad");
    ASSERT_TRUE(std::holds_alternative<core::Project>(opened));
    const auto &again = std::get<core::Project>(opened).model;
    EXPECT_EQ(core::write(again), text);
    EXPECT_EQ(machined(again), List(6, "Ra 3.2 ok 1"));
}

TEST(FaceMarks, tellOthersWhichFacesAreMachined) { // C5, as an allowance for a casting asks (R-MACH-011)
    Plate work;
    const auto hole = bore(work.model());
    work.good(mark({hole}, R"(,"finish":1.6)"));
    work.good(datum(flat(work.model(), 30, 30, 0)));
    const auto bodies = core::drawing::Evaluated::of(work.model(), {});
    const auto all = core::marks::marks_now(work.model(), bodies->plan, bodies->bodies);
    ASSERT_EQ(all.size(), 2U);
    EXPECT_TRUE(all[0].mark.machined());
    EXPECT_EQ(all[0].mark.finish, 1.6);
    EXPECT_EQ(all[0].body, "extrude-1");
    EXPECT_EQ(R"({"body":"extrude-1","face":)" + std::to_string(all[0].numbers.at(0)) + "}", hole);
    EXPECT_FALSE(all[1].mark.machined()) << "a datum alone is not machined";
}

TEST(FaceMarks, keepWhatALaterVersionWrote) {
    Plate work;
    work.good(mark({bore(work.model())}));
    auto text = core::write(work.model());
    const auto at = text.find("\"faceMarks\"");
    ASSERT_NE(at, std::string::npos);
    text.insert(text.find('{', at) + 1, "\"allowance\":2,");
    const auto read = core::read(text);
    ASSERT_TRUE(std::holds_alternative<core::Model>(read));
    commands::Work again{core::Document{std::get<core::Model>(read), core::builtin_commands()}};
    again.good(mark({bore(again.model())}, R"(,"finish":0.8)"));
    again.good(make("edit_extrude", R"({"feature":"extrude-1","width":70})"));
    EXPECT_NE(core::write(again.model()).find("\"allowance\": 2"), std::string::npos);
}

} // namespace
