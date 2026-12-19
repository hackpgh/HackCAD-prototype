// Finding a chosen part again: R-HIST-005 TC-1 to TC-5, and R-HIST-006 TC-1, TC-4 and TC-5 as far as steps go.
#include "steps.h"

#include <cmath>
#include <string>
#include <vector>

#include <gtest/gtest.h>

using eval::State;
using kernel::Part;
using naming::Outcome;

namespace {

const std::string TOP = steps::cap("extrude-1", "end"), BOTTOM = steps::cap("extrude-1", "start");

std::string side(int line, const std::string &step = "extrude-1") { return step + "/line-" + std::to_string(line) + "/side"; }

eval::Step plate(double width = 80, double depth = 40, double thickness = 10) {
    return steps::outline(1, steps::rectangle(0, 0, width, depth), 0, thickness);
}

// The plate with a fillet on the top back edge, as it was saved after a rebuild.
struct Rounded {
    eval::Cache cache;
    std::vector<eval::Step> all{plate(), steps::picking("fillet", 2, {steps::edge(TOP, side(3))}, 2)};

    Rounded() { steps::note(all, steps::build(all, cache, true)); }
    eval::BodyReport build() { return steps::build(all, cache, true); }
    const naming::Fingerprint &seen() const { return *all[1].picks[0].seen; }
    const Outcome &outcome(const eval::BodyReport &body) const { return body.steps[1].picks[0].outcome; }
};

kernel::Looks looks(const eval::BodyReport &body, Part part, const std::string &path) {
    const auto index = steps::index_of(body);
    const auto found = index.find(part, path);
    EXPECT_EQ(found.size(), 1u) << path;
    return kernel::looks(index.shape(), part, {found.at(0)})->front();
}

const std::string ROUND = naming::made_from("fillet-2", naming::join({TOP, side(3)}), "round");

// line-3 is gone and line-9 drawn instead, `back` further back.
std::vector<steps::Corner> drawn_again(double back) {
    auto corners = steps::rectangle(0, 0, 80, 40 + back);
    corners[2].id = "line-9";
    return corners;
}

eval::Step with_outline(eval::Step step, const std::vector<steps::Corner> &corners) {
    step.references["outline-0"] = steps::drawn(corners); // and the region keeps its name
    return step;
}

} // namespace

// R-HIST-005 TC-1
TEST(resolver, finds_after_a_size_change) {
    const steps::Reordered shuffled(kernel::Order::shuffled);
    Rounded part;
    EXPECT_NEAR(part.seen().looks.size, 80, 1e-6);
    EXPECT_NEAR(part.seen().diagonal, std::sqrt(80.0 * 80 + 40 * 40 + 100), 1e-5);
    part.all[0] = plate(120, 40, 25);
    const auto body = part.build();
    ASSERT_EQ(body.steps[1].state, State::built);
    EXPECT_EQ(part.outcome(body).state, Outcome::State::found);
    const auto round = looks(body, Part::face, ROUND);
    EXPECT_NEAR(round.centre.x, 60, 1e-6);
    EXPECT_GT(round.centre.y, 38);
    EXPECT_GT(round.centre.z, 23);
    EXPECT_NEAR(part.seen().looks.size, 80, 1e-6) << "stored only when the whole rebuild went well";
    steps::note(part.all, body);
    EXPECT_NEAR(part.seen().looks.size, 120, 1e-6);
    EXPECT_NEAR(part.seen().diagonal, std::sqrt(120.0 * 120 + 40 * 40 + 625), 1e-5);
}

// R-HIST-005 TC-2
TEST(resolver, takes_all_pieces_of_a_divided_edge_and_face) {
    eval::Cache cache;
    std::vector<eval::Step> all{plate(), steps::picking("user", 4, {steps::face(TOP)}),
                                steps::picking("fillet", 2, {steps::edge(TOP, side(3))}, 2)};
    steps::note(all, steps::build(all, cache, true));
    all.insert(all.begin() + 1, steps::outline(3, steps::rectangle(30, -5, 10, 50), 5, 10, "cut"));
    const auto body = steps::build(all, cache);
    ASSERT_TRUE(body.up_to_date);
    EXPECT_EQ(body.steps[2].picks[0].outcome.numbers.size(), 2u) << "both pieces, in one plane";
    EXPECT_EQ(body.steps[3].picks[0].outcome.numbers.size(), 2u);
    EXPECT_EQ(steps::index_of(body).find(Part::face, ROUND).size(), 2u);
    // Who needs one piece only, and chose the whole, has to choose again.
    auto one = steps::edge(TOP, side(3), naming::Takes::one);
    all[3].picks = {one};
    EXPECT_EQ(steps::build(all, cache).steps[3].state, State::failed);
}

// R-HIST-005 C4: the pieces of a top face at two heights are no plane.
TEST(resolver, gives_a_sketch_no_face_that_is_no_longer_one_plane) {
    eval::Cache cache;
    std::vector<eval::Step> all{steps::outline(1, steps::rectangle(0, 0, 80, 40), 0, 10), steps::picking("user", 2, {steps::face(side(1))})};
    const auto body = steps::build(all, cache);
    EXPECT_EQ(body.steps[1].state, State::built);
    const auto index = steps::index_of(body);
    // Two faces with one name that lie in different planes, made by hand: no step does this today.
    auto names = index.faces();
    for (auto &face : names)
        if (face.front() == side(3))
            face = {side(1)};
    const auto both = *naming::Index::of(index.shape(), std::make_shared<const naming::FaceNames>(names));
    EXPECT_EQ(naming::resolve(both, steps::face(side(1)))->state, Outcome::State::lost);
    EXPECT_EQ(naming::resolve(both, steps::face(side(1), naming::Takes::several))->numbers.size(), 2u);
}

// R-HIST-005 TC-3
TEST(resolver, guesses_a_line_that_was_drawn_again) {
    Rounded part;
    const auto before = part.build();
    const auto first = part.all[0];
    part.all[0] = with_outline(first, drawn_again(0));
    const auto body = part.build();
    const auto &outcome = part.outcome(body);
    EXPECT_EQ(outcome.state, Outcome::State::likely);
    ASSERT_GE(outcome.candidates.size(), 2u);
    EXPECT_NEAR(outcome.candidates[0].score, 0.84, 1e-6);
    EXPECT_LE(outcome.candidates[1].score, 0.63);
    EXPECT_EQ(outcome.candidates[0].path, naming::join({TOP, "extrude-1/line-9/side"}));
    ASSERT_EQ(body.steps[1].state, State::check);
    EXPECT_EQ(body.steps[1].check, "An edge was matched by likeness. Look whether it is right.");
    EXPECT_FALSE(body.steps[1].picks[0].now) << "a guess renews nothing";
    const auto was = looks(before, Part::face, ROUND), is = looks(body, Part::face, ROUND);
    EXPECT_NEAR(is.centre.y, was.centre.y, 1e-9);
    EXPECT_NEAR(is.size, was.size, 1e-6);
    steps::note(part.all, body);
    EXPECT_EQ(part.all[1].picks[0].path, naming::join({TOP, side(3)}));
    part.all[0] = first;
    const auto healed = part.build();
    EXPECT_EQ(part.outcome(healed).state, Outcome::State::found);
    EXPECT_EQ(healed.steps[1].state, State::built);
}

// R-HIST-005 TC-4 (a)
TEST(resolver, does_not_guess_what_moved_too_far) {
    Rounded part;
    part.all[0] = with_outline(part.all[0], drawn_again(15));
    const auto body = part.build();
    const auto &outcome = part.outcome(body);
    EXPECT_EQ(outcome.state, Outcome::State::lost);
    EXPECT_TRUE(outcome.numbers.empty());
    ASSERT_FALSE(outcome.candidates.empty());
    EXPECT_NEAR(outcome.candidates[0].score, 0.67, 0.005);
    EXPECT_EQ(outcome.candidates[0].path, naming::join({TOP, "extrude-1/line-9/side"}));
    EXPECT_EQ(body.steps[1].state, State::failed);
    EXPECT_EQ(body.steps[1].failure->error, kernel::Error::lost_reference);
}

// R-HIST-005 TC-4 (b)
TEST(resolver, does_not_choose_between_two_that_are_alike) {
    const auto with_holes = [](const std::vector<int> &which) {
        std::vector<std::vector<steps::Corner>> holes;
        for (const int i : which)
            holes.push_back({{"circle-" + std::to_string(i), 10.0 + 20 * i, 10, {3}}});
        return steps::outline(1, steps::rectangle(0, 0, 100, 20), 0, 5, "new", holes);
    };
    for (const auto order : {kernel::Order::kernel, kernel::Order::reversed, kernel::Order::shuffled}) {
        const steps::Reordered other(order);
        eval::Cache cache;
        std::vector<eval::Step> all{with_holes({1, 2, 3}), steps::picking("chamfer", 2, {steps::edge(TOP, "extrude-1/circle-2/side")}, 1)};
        const auto good = steps::build(all, cache, true);
        ASSERT_TRUE(good.up_to_date);
        steps::note(all, good);
        all[0] = with_holes({1, 3});
        const auto body = steps::build(all, cache);
        const auto &outcome = body.steps[1].picks[0].outcome;
        EXPECT_EQ(outcome.state, Outcome::State::lost);
        ASSERT_EQ(outcome.candidates.size(), 2u);
        EXPECT_NEAR(outcome.candidates[0].score, 0.54, 0.005);
        EXPECT_EQ(outcome.candidates[0].score, outcome.candidates[1].score);
        EXPECT_EQ(outcome.candidates[0].path, naming::join({TOP, "extrude-1/circle-1/side"})) << "equal ones by place";
    }
}

// One of two pieces was chosen, and the other is the only one left: the name alone would be a silent wrong answer.
TEST(resolver, does_not_take_the_other_piece_for_the_chosen_one) {
    eval::Cache cache;
    const auto slot = [](double x, double width) { return steps::outline(2, steps::rectangle(x, -5, width, 50), 5, 10, "cut"); };
    std::vector<eval::Step> all{plate(), slot(30, 10), steps::picking("user", 3, {steps::face(TOP, naming::Takes::one)})};
    const auto index = steps::index_of(steps::build({all[0], all[1]}, cache));
    std::uint32_t left = 0;
    for (const auto piece : index.find(Part::face, TOP))
        if (kernel::looks(index.shape(), Part::face, {piece})->front().centre.x < 30)
            left = piece;
    ASSERT_NE(left, 0u);
    all[2].picks[0].seen = *naming::fingerprint(index, Part::face, {left}, TOP);
    EXPECT_EQ(steps::build(all, cache).steps[2].picks[0].outcome.numbers, std::vector{left});
    all[1] = slot(-5, 45); // takes the left piece away
    const auto gone = steps::build(all, cache);
    EXPECT_NE(gone.steps[2].picks[0].outcome.state, Outcome::State::found);
    all[1] = slot(20, 10); // only moves the slot
    const auto moved = steps::build(all, cache);
    ASSERT_EQ(moved.steps[2].picks[0].outcome.state, Outcome::State::found);
    EXPECT_EQ(moved.steps[2].picks[0].outcome.numbers.size(), 1u);
}

// R-HIST-005 TC-5 and R-HIST-006 TC-5
TEST(resolver, says_when_the_maker_is_suppressed) {
    eval::Cache cache;
    std::vector<eval::Step> all{plate(), steps::outline(3, steps::rectangle(20, 10, 20, 20), 10, 8, "join"),
                                steps::picking("fillet", 4, {steps::edge(steps::cap("extrude-3", "end"), side(1, "extrude-3"))}, 2),
                                steps::hole(5, 70, 20, 10, 2, 5)};
    steps::note(all, steps::build(all, cache, true));
    all[1].suppressed = true;
    const auto body = steps::build(all, cache);
    const auto &outcome = body.steps[2].picks[0].outcome;
    EXPECT_EQ(outcome.state, Outcome::State::lost);
    EXPECT_EQ(outcome.reason, "Extrude 3 is suppressed");
    EXPECT_EQ(outcome.maker, "extrude-3");
    EXPECT_TRUE(outcome.candidates.empty()) << "nothing was compared";
    EXPECT_EQ(body.steps[2].failure->reason, "An edge that it needs is not there any longer: Extrude 3 is suppressed.");
    EXPECT_EQ(body.steps[3].state, State::not_built);
    all[1].suppressed = false;
    EXPECT_TRUE(steps::build(all, cache).up_to_date) << "heals by itself";
}

// R-HIST-006 TC-1
TEST(resolver, builds_no_part_of_a_fillet) {
    eval::Cache cache;
    std::vector<eval::Step> all{plate(), steps::picking("fillet", 2, {steps::edge(side(1), side(2)), steps::edge(side(2), side(3)),
                                                                     steps::edge(side(3), side(4)), steps::edge(side(4), side(1))}, 2)};
    const auto good = steps::build(all, cache, true);
    steps::note(all, good);
    const std::vector<steps::Corner> triangle{{"line-1", 0, 0}, {"line-2", 80, 0}, {"line-4", 40, 40}};
    all[0] = with_outline(all[0], triangle);
    eval::How how{cache, steps::types()};
    eval::Results last;
    last.bodies = {good};
    how.last_good = &last;
    const auto body = eval::evaluate({{{"extrude-1", "part-1", all}}}, how)->bodies.front();
    ASSERT_EQ(body.steps[1].state, State::failed);
    EXPECT_EQ(body.steps[1].failure->error, kernel::Error::lost_reference);
    EXPECT_EQ(body.steps[1].failure->reason, "2 edges that it needs are not there any longer.");
    EXPECT_EQ(body.steps[1].picks[0].outcome.state, Outcome::State::found);
    EXPECT_EQ(body.steps[1].picks[1].outcome.state, Outcome::State::lost);
    EXPECT_EQ(body.solid, good.solid) << "the last good one";
}

// What a name costs is counted, not timed: a lost part is compared once, and then the answer is in the cache.
TEST(resolver, of_a_guess_gives_the_same_key) {
    Rounded part;
    part.all[0] = with_outline(part.all[0], drawn_again(0));
    const auto first = part.build();
    EXPECT_EQ(part.build().key, first.key);
    EXPECT_TRUE(naming::is_weak("a+b#2"));
    EXPECT_TRUE(steps::index_of(first).find(Part::edge, "a#1+b").empty());
}

// R-HIST-005 C14: no fingerprint is stored, so a name that is not found is lost, and nothing is offered in its place.
TEST(resolver, is_lost_without_a_fingerprint) {
    Rounded part;
    part.all[1].picks[0].seen.reset(); // as stored by a file that never had a complete rebuild
    part.all[0] = with_outline(part.all[0], drawn_again(0));
    const auto body = part.build();
    const auto &outcome = part.outcome(body);
    EXPECT_EQ(outcome.state, Outcome::State::lost);
    EXPECT_TRUE(outcome.candidates.empty());
    EXPECT_EQ(body.steps[1].state, State::failed);
    // With one stored the same change is only a guess, with candidates.
    Rounded kept;
    kept.all[0] = with_outline(kept.all[0], drawn_again(0));
    EXPECT_EQ(kept.outcome(kept.build()).state, Outcome::State::likely);
}
