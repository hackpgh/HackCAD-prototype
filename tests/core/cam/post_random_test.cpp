// Random jobs on random machines: every file does what the paths of its job say, or there is none (R-CAM-024 C18, C19).
#include "post_work.h"

#include "core/cam/turn.h"

#include "one_cut.h"
#include "random_shapes.h"
#include "round_bits.h"
#include "shaped_parts.h"

#include <string>
#include <vector>

using namespace cam_work;

namespace {

struct RandomPosts : testing::TestWithParam<unsigned> {};

template <class T> const T &one_of(random_shapes::Source &random, const std::vector<T> &all) { return all[static_cast<std::size_t>(random.below(static_cast<int>(all.size())))]; }

cam::Machine any_machine(random_shapes::Source &random) {
    auto machine = random.below(2) ? started() : known_machine();
    machine.units = random.below(2) ? "in" : "mm";
    machine.file_mode = random.below(3) == 0 ? "bit" : "setup";
    machine.travel = {900, 900, 200};
    for (auto &axis : machine.axes)
        axis.direction = random.below(3) == 0 ? -1 : 1;
    const double scale = one_of(random, std::vector<double>{1, 1, 1.01, 0.99});
    machine.axes[0].scale = scale;
    machine.axes[1].scale = random.below(3) == 0 ? 1.003 : scale;
    machine.axes[2].scale = one_of(random, std::vector<double>{1, 1, 1.002});
    return machine;
}

} // namespace

// trace: R-CAM-024/V1, R-CAM-026.C1, R-CAM-027.C1
TEST_P(RandomPosts, a_controller_goes_where_the_paths_go) {
    random_shapes::Source random(GetParam() + 500);
    int posted = 0, cuts = 0, arcs = 0, refused = 0;
    std::string why;
    for (int round = 0; round < 4; ++round) {
        SCOPED_TRACE("round " + std::to_string(round));
        const std::vector<std::string> flips{"none", "x", "y"};
        const int setups = 1 + random.below(3);
        Post job(worked_on_both_sides(random, 50, 40, random.from(9, 14)),
                 {.margin = setups > 1 ? random.from(13, 20) : one_of(random, std::vector<double>{3, 8, 10}), .above = random.below(3) ? 0.0 : random.from(1, 3), .under = random.below(3) ? 0.0 : random.from(1, 3), .flip = one_of(random, flips), .zero_on_top = random.below(2) == 0});
        job.work.zero.place = one_of(random, PLACES);
        const auto size = job.whole().size();
        if (random.below(4) == 0)
            job.work.zero.at = {random.from(1, size.x - 1), random.from(1, size.y - 1), random.below(2) ? size.z : 0};
        for (int i = 0; i < setups; ++i) {
            if (i > 0)
                job.turn(one_of(random, flips));
            else
                job.go(0);
            if (random.below(3) == 0)
                job.add("face", {}, flat(12));
            if (const auto floors = job.floors(); !floors.empty())
                job.add("pocket", floors, flat(random.below(2) ? 6 : 4));
            if (random.below(2) || job.work.setups.back().operations.empty())
                job.add("bore", job.round(), flat(6));
            if (i + 1 == setups)
                job.add("contour", job.walls(), flat(6), cutting({{"tabs", tabs(random.below(2) ? 4 : 0, 6, 2)}}));
        }
        // Pins where the blank is turned; the program says no where they do not fit.
        for (std::size_t i = 1; i < job.work.setups.size(); ++i)
            if (job.work.setups[i].flip != job.work.setups[i - 1].flip)
                job.work.setups[i].pins = cam::new_pins(*job.document().snapshot(), job.work, i, 3).pins;
        if (random.below(2))
            for (auto &setup : job.work.setups)
                setup.holding = {.kind = "clamps", .clamps = {{.x = -60, .y = 5, .width = 50, .depth = 20, .height = random.from(5, 40)}}};
        job.machine = any_machine(random);
        const bool dry_run = random.below(2) == 0;
        job.ready(0.8);
        if (job.proof.outcome == cam::Simulation::Outcome::findings) {
            // A finding keeps every file away; for the moves in them the job counts as if there was none.
            expect_refused(job.post(dry_run), "finding");
            job.proof.outcome = cam::Simulation::Outcome::passed;
            job.proof.findings.clear();
            ++refused;
        }
        const auto posting = job.post(dry_run);
        if (!posting.reasons.empty()) {
            // Without a path for each operation there is nothing to simulate.
            EXPECT_FALSE(posting.reasons.size() == 1 && posting.reasons[0].code == "no_simulation");
            for (const auto &reason : posting.reasons)
                EXPECT_TRUE(reason.code == "no_simulation" || reason.code == "zero_cut_away" || reason.code == "thickness" || reason.code == "operation" || reason.code == "pins") << reason.code << ": " << reason.text;
            EXPECT_TRUE(posting.files.empty());
            for (const auto &reason : posting.reasons)
                why += reason.code + (reason.code == "operation" ? "(" + reason.text + ") " : " ");
            ++refused;
            continue;
        }
        ++posted;
        const auto compared = expect_same_moves(posting, job.program(job.machine), job.machine, dry_run);
        cuts += compared.cuts;
        arcs += compared.arcs;
        if (HasFailure())
            return;
    }
    RecordProperty("posted", posted);
    RecordProperty("refused", refused);
    RecordProperty("why", why);
    RecordProperty("cuts", cuts);
    RecordProperty("arcs", arcs);
}

INSTANTIATE_TEST_SUITE_P(jobs, RandomPosts, testing::Range(1U, 31U));
