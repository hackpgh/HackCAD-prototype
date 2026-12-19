// Where a sketch on a face lies when later steps change or break that face: R-SKT-006 TC-6 (#276) and TC-7 (#277).
#include "core/attach/attachment.h"
#include "core/bodies.h"
#include "core/commands.h"
#include "core/document.h"
#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/model.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <memory>
#include <string>
#include <variant>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "sketch_fixtures.h"

using namespace core;
using kernel::Vec3;

namespace {

const std::string TOP = "region(line-1,line-2,line-3,line-4)/end"; // of the block

// A block of 100 x 60 x 10 mm; on its top a sketch with a square of 10 mm, off the middle; a boss of 10 mm joined from it.
struct Shelf : commands::Work {
    Shelf() {
        good(commands::part("Shelf"));
        good(commands::extrude("part-1", 100, 60, 10));
        const json::Value drawn{sketch::to_json(fixtures::rectangle(20, 10, 10, 10))};
        good(commands::make("add_sketch", R"({"part":"part-1","entities":)" + json::write(*drawn.member("entities")) +
                                              R"(,"constraints":)" + json::write(*drawn.member("constraints")) +
                                              R"(,"attachment":{"face":{"feature":"extrude-1","path":"extrude-1/)" + TOP + R"("}}})"));
        good(join(10)); // extrude-2
    }
    std::string join(double distance) const {
        const auto drawn = std::get<sketch::Sketch>(sketch::from_json(attach::feature_of(model(), "sketch-1")->params));
        const auto regions = sketch::regions(drawn).list;
        EXPECT_EQ(regions.size(), 1U);
        return commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":[")" + regions.front().name +
                                                 R"("],"operation":"join","distance":)" + std::to_string(distance) + "}");
    }
    attach::Place place() const { return attach::place_of(model(), *attach::feature_of(model(), "sketch-1")); }
    kernel::Measures body() const {
        const auto made = core::shape(model(), "extrude-1");
        EXPECT_TRUE(made && *made) << (made && !*made ? made->failure().reason : "");
        const auto measured = kernel::volume_and_box(**made);
        EXPECT_TRUE(measured);
        return *measured;
    }
};

void expect_near(const Vec3 &is, const Vec3 &want, double by = 1e-6) {
    EXPECT_NEAR(is.x, want.x, by);
    EXPECT_NEAR(is.y, want.y, by);
    EXPECT_NEAR(is.z, want.z, by);
}

} // namespace

// R-SKT-006 TC-6. The sketch lies where the face was before it, not where a later step that cut its square into the face moved
// the face's centroid; the boss lies under its square.
TEST(sketch_place, stays_where_it_was_drawn_when_a_later_step_changes_its_face) {
    Shelf shelf;
    const auto place = shelf.place();
    EXPECT_FALSE(place.lost);
    expect_near(place.face.plane.origin, {50, 30, 10});
    const auto measured = shelf.body();
    EXPECT_NEAR(measured.volume, 100 * 60 * 10 + 10 * 10 * 10, 1e-3);
    EXPECT_NEAR(measured.high.z, 20, 1e-6);

    // A second extrude of the same sketch lies where the first one does: 5 mm more on the boss, nothing beside it.
    shelf.good(shelf.join(15));
    expect_near(shelf.place().face.plane.origin, {50, 30, 10});
    EXPECT_NEAR(shelf.body().volume, 100 * 60 * 10 + 10 * 10 * 15, 1e-3);
}

// R-SKT-006 TC-7. A later step that fails leaves the sketch on its face, not on the Top plane, and not lost.
TEST(sketch_place, stays_on_its_face_when_a_later_step_fails) {
    Shelf shelf;
    shelf.good(shelf.join(25.4));
    const auto whole = shelf.model(); // before anything failed
    shelf.good(commands::make("edit_extrude", R"({"feature":"extrude-3","offset":500})"));
    const auto made = core::shape(shelf.model(), "extrude-1");
    ASSERT_TRUE(made);
    ASSERT_FALSE(*made); // extrude-3 failed
    const auto place = shelf.place();
    EXPECT_FALSE(place.lost);
    expect_near(place.face.plane.origin, {50, 30, 10});
    EXPECT_FALSE(attach::feature_of(shelf.model(), "sketch-1")->params.contains("lastPlane"));

    // The block grows to 12 mm while extrude-3 still fails: the sketch follows its face and is not marked lost.
    shelf.good(commands::make("edit_extrude", R"({"feature":"extrude-1","distance":12})"));
    ASSERT_FALSE(*core::shape(shelf.model(), "extrude-1"));
    EXPECT_FALSE(shelf.place().lost);
    expect_near(shelf.place().face.plane.origin, {50, 30, 12});
    EXPECT_FALSE(attach::feature_of(shelf.model(), "sketch-1")->params.contains("lastPlane"));

    // Both changes in one: the block changed and a later step failed. Settling does not put the sketch at a last plane.
    auto settled = shelf.model();
    attach::settle(whole, settled);
    EXPECT_FALSE(attach::feature_of(settled, "sketch-1")->params.contains("lastPlane"));

    // Opened again, as another HackCAD might have saved it, it is not marked lost either.
    auto opened = std::get<Model>(core::read(core::write(shelf.model())));
    attach::mark_lost(opened);
    EXPECT_FALSE(attach::feature_of(opened, "sketch-1")->params.contains("lastPlane"));
    const auto again = attach::place_of(opened, *attach::feature_of(opened, "sketch-1"));
    EXPECT_FALSE(again.lost);
    expect_near(again.face.plane.origin, {50, 30, 12});
}
