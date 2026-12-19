// Sketches that have lost a face or an edge, and how they get one again: R-HIST-005 C7 to C13, R-HIST-006 TC-2, TC-4 and TC-5.
#include "core/attach/attachment.h"
#include "core/attach/repair.h"
#include "core/commands.h"
#include "core/session.h"

#include <memory>
#include <string>
#include <utility>
#include <variant>

#include <gtest/gtest.h>

#include "broken_links.h"
#include "commands.h"
#include "temporary.h"

using namespace core;

namespace {

const std::string TOP = "region(line-1,line-2,line-3,line-4)/end";

std::string on_face(const std::string &feature, const std::string &side) {
    return R"({"face":{"feature":")" + feature + R"(","path":")" + feature + "/" + side + R"("}})";
}

std::string add_sketch(const std::string &attachment, const std::string &entities = "[]") {
    return commands::make("add_sketch", R"({"part":"part-1","entities":)" + entities + R"(,"constraints":[],"attachment":)" + attachment + "}");
}

// An open project that commands are given to as a member would.
struct Bench {
    std::unique_ptr<Session> session;

    Bench() : session(std::make_unique<Session>()) {
        good(commands::part("Box"));
        good(commands::extrude("part-1", 40, 20, 10));
    }
    explicit Bench(const std::string &bytes) : session(std::make_unique<Session>(Project{opened(bytes), nullptr, {}})) {}

    std::string run(const std::string &command) const {
        const auto done = session->execute(command);
        const auto *refusal = std::get_if<Refusal>(&done);
        return refusal ? refusal->reason : "ok";
    }
    void good(const std::string &command) const { EXPECT_EQ(run(command), "ok") << command; }
    const Model &model() const { return *session->document().snapshot(); }
    json::Value repair(const std::string &sketch = "sketch-1") const {
        return attach::read_repair(*session, *json::parse(R"({"feature":")" + sketch + "\"}"));
    }
    std::string missing() const { return json::write(*repair().member("missing")); }
    json::Value first() const { return repair().member("missing")->as<json::Array>()->at(0); }
    std::string params() const { return json::write(json::Value{attach::feature_of(model(), "sketch-1")->params}); }
    kernel::Plane plane() const { return attach::place_of(model(), *attach::feature_of(model(), "sketch-1")).face.plane; }
};

std::string text(const json::Value &value, const char *name) {
    const auto *found = value.member(name);
    const auto *text = found ? found->as<std::string>() : nullptr;
    return text ? *text : "";
}

const json::Array &candidates(const json::Value &one) { return *one.member("candidates")->as<json::Array>(); }

// A box with a sketch on its right side, whose line has another ID now than when the sketch was made.
std::string drawn_again() {
    const Bench bench;
    bench.good(add_sketch(on_face("extrude-1", "line-2/side")));
    return with_other_names(bench.model(), "sketch-1", "extrude-1/line-2/side", "extrude-1/line-9/side");
}

} // namespace

// R-HIST-005 C7, C10: a guess is told as one and changes nothing.
TEST(repair, a_guess_waits_for_somebody) {
    const Bench bench(drawn_again());
    const auto before = bench.params();
    const auto one = bench.first();
    EXPECT_EQ(text(one, "kind"), "face");
    EXPECT_EQ(text(one, "state"), "likely");
    EXPECT_EQ(text(one, "maker"), "Extrude 1");
    ASSERT_FALSE(candidates(one).empty());
    EXPECT_GE(*candidates(one)[0].member("score")->as<double>(), 0.8);
    for (std::size_t i = 1; i < candidates(one).size(); ++i)
        EXPECT_LE(*candidates(one)[i].member("score")->as<double>(), *candidates(one)[0].member("score")->as<double>() - 0.1);
    EXPECT_LE(candidates(one).size(), 3u);
    const auto waiting = json::write(attach::sketches_to_check(bench.model()));
    EXPECT_NE(waiting.find("sketch-1"), std::string::npos) << waiting;
    EXPECT_EQ(bench.params(), before);

    // Another change of the project does not make the guess the truth either.
    bench.good(commands::part("Other"));
    bench.good(commands::extrude("part-2", 5, 5, 5));
    EXPECT_EQ(bench.params(), before);
    EXPECT_EQ(text(bench.first(), "state"), "likely");

    // "Looks right": one step that undo takes back exactly.
    bench.good(commands::make("attach_sketch", R"({"feature":"sketch-1","attachment":)" + json::write(*candidates(one)[0].member("attachment")) + "}"));
    EXPECT_EQ(bench.missing(), "[]");
    EXPECT_NE(bench.params().find("extrude-1/line-2/side"), std::string::npos);
    EXPECT_EQ(bench.params().find("line-9"), std::string::npos);
    EXPECT_EQ(json::write(attach::sketches_to_check(bench.model())), "[]");
    EXPECT_TRUE(bench.session->undo());
    EXPECT_EQ(bench.params(), before);
    EXPECT_EQ(text(bench.first(), "state"), "likely");
}

// A project in which a face has another name than its sketch says, as after a change of the program: the sketch does not move.
TEST(repair, a_sketch_stays_where_it_was_when_a_file_is_opened) {
    const Bench made;
    made.good(add_sketch(on_face("extrude-1", "line-2/side")));
    const auto was = made.plane();
    for (const auto *now : {"extrude-1/line-9/side", "extrude-9/line-2/side"}) { // guessed, and lost
        const Bench bench(with_other_names(made.model(), "sketch-1", "extrude-1/line-2/side", now));
        const auto is = bench.plane();
        EXPECT_NEAR(is.origin.x, was.origin.x, 1e-9) << now;
        EXPECT_NEAR(is.origin.y, was.origin.y, 1e-9) << now;
        EXPECT_NEAR(is.origin.z, was.origin.z, 1e-9) << now;
        EXPECT_NEAR(is.normal.x, was.normal.x, 1e-9) << now;
        EXPECT_NEAR(is.x_axis.y, was.x_axis.y, 1e-9) << now;
        EXPECT_NE(bench.missing(), "[]") << now;
        EXPECT_FALSE(bench.session->state().unsaved) << now;
    }
}

// R-HIST-006 TC-5: the same candidates, scores and reason after the file was saved and opened.
TEST(repair, says_the_same_after_reopening) {
    const Temporary folder;
    const auto path = folder.path("broken.hackcad");
    const Bench bench(drawn_again());
    const auto before = bench.missing();
    ASSERT_NE(before, "[]");
    ASSERT_FALSE(bench.session->save(path));
    const auto again = Session::open(path, {}, {});
    const auto *session = std::get_if<std::unique_ptr<Session>>(&again);
    ASSERT_TRUE(session);
    EXPECT_EQ(json::write(*attach::read_repair(**session, *json::parse(R"({"feature":"sketch-1"})")).member("missing")), before);
}

// R-HIST-006 TC-2 and TC-4: the step that made the face is deleted; the sketch stays where it was, and undo heals it.
TEST(repair, the_step_under_a_sketch_is_deleted) {
    const Bench bench;
    bench.good(commands::extrude("part-1", 12, 12, 20));
    bench.good(add_sketch(on_face("extrude-2", TOP), R"([{"id":"circle-1","kind":"circle","center":[0,0],"radius":5}])"));
    const auto whole = bench.params();
    const auto before = bench.plane();
    bench.good(commands::make("delete_feature", R"({"feature":"extrude-2"})"));
    const auto after = bench.plane();
    EXPECT_NEAR(after.origin.z, 20, 1e-9);
    EXPECT_NEAR(after.origin.x, before.origin.x, 1e-9);
    EXPECT_NE(bench.params().find("circle-1"), std::string::npos);
    const auto one = bench.first();
    EXPECT_EQ(text(one, "state"), "lost");
    EXPECT_EQ(text(one, "what"), "Top face");
    EXPECT_EQ(text(one, "maker"), "Extrude 2");
    for (const auto &candidate : candidates(one))
        EXPECT_LT(*candidate.member("score")->as<double>(), 0.8);
    EXPECT_TRUE(bench.session->undo());
    EXPECT_EQ(bench.params(), whole);
    EXPECT_EQ(bench.missing(), "[]");
}

// R-HIST-005 C7 for an edge, and R-HIST-006 C4: another edge takes its place, or none.
TEST(repair, a_projected_edge_is_followed_again) {
    const Bench made;
    made.good(add_sketch(on_face("extrude-1", TOP)));
    made.good(commands::make("project_edges", R"({"feature":"sketch-1","edges":[{"feature":"extrude-1","path":"extrude-1/line-2/side+extrude-1/)" + TOP + R"("}]})"));
    const Bench bench(with_other_names(made.model(), "sketch-1", "extrude-1/line-2/side+", "extrude-1/line-9/side+"));
    const auto one = bench.first();
    EXPECT_EQ(text(one, "kind"), "edge");
    const auto entity = text(one, "entity");
    EXPECT_FALSE(entity.empty());
    ASSERT_FALSE(candidates(one).empty());
    bench.good(commands::make("relink_edge", R"({"feature":"sketch-1","entity":")" + entity + R"(","edge":)" + json::write(*candidates(one)[0].member("edge")) + "}"));
    EXPECT_EQ(bench.missing(), "[]");
    EXPECT_TRUE(bench.session->undo());
    bench.good(commands::make("break_link", R"({"feature":"sketch-1","entities":[")" + entity + "\"]}"));
    EXPECT_EQ(bench.missing(), "[]");
}

// R-HIST-005 C15: a sketch keeps its plane, and a projected shape its form, through rebuilds until a person accepts a likely match.
TEST(repair, a_step_with_its_own_state_does_not_follow_a_likely_match) {
    const Bench made;
    made.good(add_sketch(on_face("extrude-1", "line-2/side")));
    const auto was = made.plane();
    const Bench sketch(with_other_names(made.model(), "sketch-1", "extrude-1/line-2/side", "extrude-1/line-9/side"));
    ASSERT_EQ(text(sketch.first(), "state"), "likely");
    ASSERT_FALSE(candidates(sketch.first()).empty());
    const auto params = sketch.params();
    // The block under it is made longer: rebuilds follow, and the sketch is where it was.
    sketch.good(commands::make("edit_extrude", R"({"feature":"extrude-1","distance":25})"));
    sketch.good(commands::part("Other"));
    const auto is = sketch.plane();
    EXPECT_NEAR(is.origin.x, was.origin.x, 1e-9);
    EXPECT_NEAR(is.origin.y, was.origin.y, 1e-9);
    EXPECT_NEAR(is.origin.z, was.origin.z, 1e-9);
    EXPECT_NEAR(is.normal.x, was.normal.x, 1e-9);
    EXPECT_NEAR(is.normal.y, was.normal.y, 1e-9);
    EXPECT_EQ(sketch.params(), params);
    EXPECT_NE(sketch.missing(), "[]") << "still waiting for a person; the block moved away from it";

    // The same for the form of a projected edge.
    const Bench edged;
    edged.good(add_sketch(on_face("extrude-1", TOP)));
    edged.good(commands::make("project_edges", R"({"feature":"sketch-1","edges":[{"feature":"extrude-1","path":"extrude-1/line-2/side+extrude-1/)" + TOP + R"("}]})"));
    const Bench projected(with_other_names(edged.model(), "sketch-1", "extrude-1/line-2/side+", "extrude-1/line-9/side+"));
    ASSERT_EQ(text(projected.first(), "kind"), "edge");
    const auto form = json::write(*json::Value{attach::feature_of(projected.model(), "sketch-1")->params}.member("entities"));
    projected.good(commands::make("edit_extrude", R"({"feature":"extrude-1","distance":25})"));
    EXPECT_EQ(json::write(*json::Value{attach::feature_of(projected.model(), "sketch-1")->params}.member("entities")), form);
    EXPECT_NE(projected.params().find("line-9"), std::string::npos);
    EXPECT_EQ(text(projected.first(), "kind"), "edge");
}

// R-HIST-006 C11: opening a file whose sketch does not find its face keeps it where it was, to check, and is no change of the file.
TEST(repair, a_face_not_found_at_opening_is_to_check_and_no_change) {
    const Bench made;
    made.good(add_sketch(on_face("extrude-1", "line-2/side")));
    const auto was = made.plane();
    EXPECT_EQ(json::write(attach::sketches_to_check(made.model())), "[]");
    for (const auto *now : {"extrude-1/line-9/side", "extrude-9/line-2/side"}) {
        const Bench bench(with_other_names(made.model(), "sketch-1", "extrude-1/line-2/side", now));
        const auto waiting = json::write(attach::sketches_to_check(bench.model()));
        EXPECT_NE(waiting.find("sketch-1"), std::string::npos) << now << ": " << waiting;
        EXPECT_NE(waiting.find("What it lies on cannot be found."), std::string::npos) << waiting;
        const auto is = bench.plane();
        EXPECT_NEAR(is.origin.x, was.origin.x, 1e-9) << now;
        EXPECT_NEAR(is.origin.y, was.origin.y, 1e-9) << now;
        EXPECT_NEAR(is.origin.z, was.origin.z, 1e-9) << now;
        EXPECT_FALSE(bench.session->state().unsaved) << now;
        EXPECT_FALSE(bench.session->undo()) << now << ": opening is no step of the history";
    }
}
