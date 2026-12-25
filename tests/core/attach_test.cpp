// What a sketch lies on: R-SKT-005 TC-1 to TC-5, R-SKT-006 TC-1 and TC-2, R-SKT-007 TC-1, TC-4 and TC-5.
#include "core/attach/attachment.h"
#include "core/attach/offers.h"
#include "core/attach/sketch_faces.h"
#include "core/attach/views.h"
#include "core/bodies.h"
#include "core/commands.h"
#include "core/document.h"
#include "core/schema.h"
#include "core/sketch/sketch.h"
#include "hackcad/hc_api.h"

#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "command_work.h"
#include "sketch_fixtures.h"

using namespace core;
using attach::FaceName;
using attach::Fit;
using attach::Made;
using kernel::Vec3;

namespace {

void expect_near(const Vec3 &is, const Vec3 &want, double by = 1e-9) {
    EXPECT_NEAR(is.x, want.x, by);
    EXPECT_NEAR(is.y, want.y, by);
    EXPECT_NEAR(is.z, want.z, by);
}

void expect_plane(const kernel::Plane &is, const Vec3 &origin, const Vec3 &normal, const Vec3 &x_axis) {
    expect_near(is.origin, origin, 1e-6);
    expect_near(is.normal, normal);
    expect_near(is.x_axis, x_axis);
}

// A document that commands are given to as a member would.
struct Work : commands::Work {
    const Feature &feature(const std::string &id) const { return *attach::feature_of(model(), id); }
    attach::Place place(const std::string &sketch) const { return attach::place_of(model(), feature(sketch)); }
};

std::string on_face(const std::string &feature, const std::string &side) {
    return R"({"face":{"feature":")" + feature + R"(","path":")" + feature + "/" + side + R"("}})";
}

std::string add_sketch(const std::string &part, const std::string &attachment, const sketch::Sketch &drawn = {}) {
    const json::Value shapes{sketch::to_json(drawn)};
    return commands::make("add_sketch", R"({"part":")" + part + R"(","entities":)" + json::write(*shapes.member("entities")) +
                                            R"(,"constraints":)" + json::write(*shapes.member("constraints")) +
                                            (attachment.empty() ? "" : R"(,"attachment":)" + attachment) + "}");
}

std::string attach_to(const std::string &sketch, const std::string &attachment) {
    return commands::make("attach_sketch", R"({"feature":")" + sketch + R"(","attachment":)" + attachment + "}");
}

std::string delete_feature(const std::string &id) { return commands::make("delete_feature", R"({"feature":")" + id + "\"}"); }

// Four lines and six constraints.
sketch::Sketch four_lines() {
    auto drawn = fixtures::rectangle(-5, -5, 10, 10);
    drawn.constraints.resize(6);
    return drawn;
}

// A cylinder along Z from the origin, as no document can have one yet.
kernel::Shape cylinder(double radius, double height) {
    const auto made = kernel::extrude({{kernel::Circle{{0, 0}, radius}}, {}, {}}, {0, 0, 1}, height);
    EXPECT_TRUE(made);
    return *made;
}

// The number of a face that is flat or not, the one with the highest centroid first.
std::uint32_t face_where(const kernel::Shape &shape, bool flat) {
    std::uint32_t best = 0;
    double highest = -1e9;
    for (std::uint32_t i = 1; i <= static_cast<std::uint32_t>(kernel::measure(shape)->faces); ++i) {
        if (kernel::measure_face(shape, i)->flat != flat)
            continue;
        const double z = flat ? kernel::flat_face(shape, i)->plane.origin.z : 0;
        if (z > highest) {
            highest = z;
            best = i;
        }
    }
    return best;
}

kernel::FlatFace sized(double width, double height) { return {{}, width, height}; }

} // namespace

// R-SKT-005 TC-1
TEST(attachment, lies_on_a_plate_with_its_origin_at_the_centroid) {
    Work work;
    work.good(commands::part("Plate"));
    work.good(commands::extrude("part-1", 508, 355.6, 19));
    work.good(add_sketch("part-1", on_face("extrude-1", "region(line-1,line-2,line-3,line-4)/end")));
    const auto place = work.place("sketch-1");
    EXPECT_FALSE(place.lost);
    expect_plane(place.face.plane, {254, 177.8, 19}, {0, 0, 1}, {1, 0, 0});
    EXPECT_NEAR(place.face.width, 508, 1e-6);
    EXPECT_NEAR(place.face.height, 355.6, 1e-6);
}

// R-SKT-005 C3, C4, C6 for every side of a box, with the longest edge along each axis.
TEST(attachment, gives_every_side_of_a_box_its_outward_normal_and_a_positive_x_axis) {
    struct Want {
        const char *side;
        Vec3 origin, normal, x_axis;
    };
    for (const auto &[side, origin, normal, x_axis] :
         {Want{"region(line-1,line-2,line-3,line-4)/start", {10, 20, 0}, {0, 0, -1}, {0, 1, 0}}, {"region(line-1,line-2,line-3,line-4)/end", {10, 20, 30}, {0, 0, 1}, {0, 1, 0}},
          {"line-1/side", {10, 0, 15}, {0, -1, 0}, {0, 0, 1}}, {"line-2/side", {20, 20, 15}, {1, 0, 0}, {0, 1, 0}},
          {"line-3/side", {10, 40, 15}, {0, 1, 0}, {0, 0, 1}}, {"line-4/side", {0, 20, 15}, {-1, 0, 0}, {0, 1, 0}}}) {
        SCOPED_TRACE(side);
        Work work;
        work.good(commands::part("Box"));
        work.good(commands::extrude("part-1", 20, 40, 30));
        work.good(add_sketch("part-1", on_face("extrude-1", side)));
        expect_plane(work.place("sketch-1").face.plane, origin, normal, x_axis);
    }
}

// Of two equally long edges, the one along X decides, not the order of the kernel.
TEST(attachment, takes_the_x_axis_of_the_project_on_a_square) {
    const auto cube = kernel::box(10, 10, 10);
    for (std::uint32_t i = 1; i <= 6; ++i) {
        const auto flat = kernel::flat_face(*cube, i);
        ASSERT_TRUE(flat);
        const bool across = std::abs(flat->plane.normal.x) > 0.5;
        expect_near(flat->plane.x_axis, across ? Vec3{0, 1, 0} : Vec3{1, 0, 0});
    }
}

// R-SKT-005 TC-2
TEST(attachment, lies_on_a_round_end_with_the_x_axis_of_the_project) {
    const auto shape = cylinder(11, 10);
    const auto flat = kernel::flat_face(shape, face_where(shape, true));
    ASSERT_TRUE(flat);
    expect_plane(flat->plane, {0, 0, 10}, {0, 0, 1}, {1, 0, 0});
    EXPECT_NEAR(flat->width, 22, 1e-6);
    EXPECT_NEAR(flat->height, 22, 1e-6);
}

// R-SKT-005 C5 and C6
TEST(attachment, has_an_x_axis_where_no_edge_is_straight) {
    expect_near(kernel::level_axis({1, 0, 0}), {0, 1, 0});
    expect_near(kernel::level_axis({-1, 0, 0}), {0, 1, 0});
    expect_near(kernel::level_axis({0, -1, 0}), {1, 0, 0});
    const double half = std::sqrt(0.5);
    expect_near(kernel::level_axis({half, 0, half}), {half, 0, -half});
    expect_near(kernel::pointing_up({-0.9, 0.1, 0.4}), {0.9, -0.1, -0.4});
    expect_near(kernel::pointing_up({0.1, 0.2, -0.9}), {-0.1, -0.2, 0.9});
}

// R-SKT-005 TC-3
TEST(attachment, reaches_a_body_of_another_part) {
    Work work;
    work.good(commands::part("Rail"));
    work.good(commands::extrude("part-1", 600, 20, 40));
    work.good(commands::part("End plate"));
    const auto rail = work.model().parts[0];
    work.good(add_sketch("part-2", on_face("extrude-1", "line-2/side")));
    ASSERT_EQ(work.model().parts[1]->features.size(), 1U);
    EXPECT_EQ(work.model().parts[1]->features[0]->id, "sketch-1");
    EXPECT_EQ(work.model().parts[0], rail); // the very same, so nothing of it changed
    expect_plane(work.place("sketch-1").face.plane, {600, 10, 20}, {1, 0, 0}, {0, 0, 1});
}

// R-SKT-005 TC-4
TEST(attachment, is_saved_as_the_name_of_the_face) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::extrude("part-1", 40, 20, 10));
    work.good(add_sketch("part-1", on_face("extrude-1", "line-2/side")));
    const auto &params = work.feature("sketch-1").params;
    // What the face looks like is there to find something similar when the face is gone (R-HIST-005.C1), not to draw on.
    EXPECT_EQ(json::write(params.at("attachment")),
              R"({"face":{"feature":"extrude-1","path":"extrude-1/line-2/side","seen":{"centre":[40,10,5],)"
              R"("diagonal":45.825757,"direction":[1,0,0],"form":"flat","neighbours":["extrude-1/line-1/side",)"
              R"("extrude-1/line-3/side","extrude-1/region(line-1,line-2,line-3,line-4)/end",)"
              R"("extrude-1/region(line-1,line-2,line-3,line-4)/start"],"size":200}}})");
    EXPECT_EQ(params.size(), 3U); // with entities and constraints: no plane anywhere
    auto again = core::read(core::write(work.model()));
    ASSERT_TRUE(std::holds_alternative<Model>(again)) << std::get<Refusal>(again).reason;
    const auto &opened = std::get<Model>(again);
    expect_plane(attach::place_of(opened, *attach::feature_of(opened, "sketch-1")).face.plane, {40, 10, 5}, {1, 0, 0}, {0, 1, 0});
}

// R-SKT-005 TC-5 and TC-7
TEST(attachment, lies_on_origin_and_datum_planes) {
    Work work;
    work.good(commands::part("Empty"));
    work.good(commands::make("add_plane", R"({"part":"part-1","base":"top","offset":25})"));
    work.good(add_sketch("part-1", R"({"plane":"right"})"));
    work.good(add_sketch("part-1", R"({"datum":"plane-1"})"));
    expect_plane(work.place("sketch-1").face.plane, {0, 0, 0}, {1, 0, 0}, {0, 1, 0});
    expect_plane(work.place("sketch-2").face.plane, {0, 0, 25}, {0, 0, 1}, {1, 0, 0});
    work.good(add_sketch("part-1", R"({"plane":"front","offset":-8})"));
    expect_plane(work.place("sketch-3").face.plane, {0, 8, 0}, {0, -1, 0}, {1, 0, 0});
    work.good(add_sketch("part-1", "")); // as files from before have it
    expect_plane(work.place("sketch-4").face.plane, {0, 0, 0}, {0, 0, 1}, {1, 0, 0});
    // A datum plane that goes leaves its sketch where it was.
    work.good(delete_feature("plane-1"));
    EXPECT_TRUE(work.place("sketch-2").lost);
    expect_plane(work.place("sketch-2").face.plane, {0, 0, 25}, {0, 0, 1}, {1, 0, 0});
}

// R-SKT-005 TC-6
TEST(attachment, is_refused_when_there_is_no_such_face) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::extrude("part-1", 40, 20, 10));
    for (const auto &attachment :
         {on_face("extrude-2", "region(line-1,line-2,line-3,line-4)/end"), on_face("extrude-1", "line-5/side"), on_face("extrude-1", "3"),
          std::string(R"({"datum":"plane-1"})"), std::string(R"({"datum":"extrude-1"})"),
          std::string(R"({"face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"at":[1,2]})")})
        EXPECT_NE(work.run(add_sketch("part-1", attachment)).find("cannot carry a sketch"), std::string::npos) << attachment;
    EXPECT_NE(work.run(add_sketch("part-1", R"({"plane":"left"})")), "ok");
    EXPECT_EQ(work.model().parts[0]->features.size(), 1U);
    EXPECT_NE(work.run(attach_to("extrude-1", R"({"plane":"top"})")).find("not a sketch"), std::string::npos);
}

// R-SKT-006 TC-1
TEST(attachment, follows_its_face) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::extrude("part-1", 100, 60, 10));
    sketch::Sketch drawn;
    drawn.entities = {fixtures::circle("circle-1", 10, 5, 3)};
    work.good(add_sketch("part-1", on_face("extrude-1", "region(line-1,line-2,line-3,line-4)/end"), drawn));
    expect_near(work.place("sketch-1").face.plane.origin, {50, 30, 10}, 1e-6);

    work.good(commands::make("edit_extrude", R"({"feature":"extrude-1","distance":20,"width":140})"));
    const auto plane = work.place("sketch-1").face.plane;
    expect_plane(plane, {70, 30, 20}, {0, 0, 1}, {1, 0, 0});
    const auto kept = std::get<sketch::Sketch>(sketch::from_json(work.feature("sketch-1").params));
    const auto &circle = kept.find("circle-1")->numbers;
    EXPECT_EQ(circle, (std::vector<double>{10, 5, 3}));
    // In the project: x along the x axis of the plane, y along Y, as its normal is Z.
    expect_near({plane.origin.x + circle[0], plane.origin.y + circle[1], plane.origin.z}, {80, 35, 20}, 1e-6);
}

// R-SKT-006 TC-2 and TC-5
TEST(attachment, stays_where_it_was_when_its_face_is_gone) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::extrude("part-1", 100, 60, 10));
    work.good(commands::extrude("part-1", 30, 20, 25)); // the boss
    work.good(add_sketch("part-1", on_face("extrude-2", "region(line-1,line-2,line-3,line-4)/end"), four_lines()));
    const auto before = work.place("sketch-1");
    ASSERT_FALSE(before.lost);

    work.good(delete_feature("extrude-2"));
    const auto after = work.place("sketch-1");
    EXPECT_TRUE(after.lost);
    expect_plane(after.face.plane, before.face.plane.origin, before.face.plane.normal, before.face.plane.x_axis);
    const auto kept = std::get<sketch::Sketch>(sketch::from_json(work.feature("sketch-1").params));
    EXPECT_EQ(kept.entities.size(), 4U);
    EXPECT_EQ(kept.constraints.size(), 6U);

    // It survives a save, and so does what it was attached to.
    const auto again = core::read(core::write(work.model()));
    const auto &opened = std::get<Model>(again);
    const auto lost = attach::place_of(opened, *attach::feature_of(opened, "sketch-1"));
    EXPECT_TRUE(lost.lost);
    expect_near(lost.face.plane.origin, {15, 10, 25}, 1e-6);

    // One undo brings the face back, and the sketch lies on it again.
    EXPECT_TRUE(work.document.undo());
    EXPECT_FALSE(work.place("sketch-1").lost);
    EXPECT_FALSE(work.feature("sketch-1").params.contains("lastPlane"));
    EXPECT_TRUE(work.document.redo());

    // A new face in one step, with the same shapes (R-SKT-006 C5).
    const auto shapes = json::write(work.feature("sketch-1").params.at("entities"));
    work.good(attach_to("sketch-1", on_face("extrude-1", "region(line-1,line-2,line-3,line-4)/end")));
    EXPECT_FALSE(work.place("sketch-1").lost);
    expect_near(work.place("sketch-1").face.plane.origin, {50, 30, 10}, 1e-6);
    EXPECT_FALSE(work.feature("sketch-1").params.contains("lastPlane"));
    EXPECT_EQ(json::write(work.feature("sketch-1").params.at("entities")), shapes);
    EXPECT_TRUE(work.document.undo());
    EXPECT_TRUE(work.place("sketch-1").lost);
}

// R-SKT-006 TC-4. The whole part of the face may go, and a formula may give a body no size; the sketch is lost only as long as that lasts.
TEST(attachment, is_lost_and_found_with_its_body) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::part("Cover"));
    work.good(commands::make("add_parameter", R"({"name":"tall","formula":"12","kind":"length"})"));
    work.good(commands::extrude("part-1", 100, 60, 10));
    work.good(commands::make("edit_extrude", R"({"feature":"extrude-1","distance":"tall"})"));
    work.good(add_sketch("part-2", on_face("extrude-1", "region(line-1,line-2,line-3,line-4)/end"), four_lines()));
    expect_near(work.place("sketch-1").face.plane.origin, {50, 30, 12}, 1e-6);
    const auto tall = [](const std::string &formula) {
        return commands::make("edit_parameter", R"({"parameter":"parameter-1","formula":")" + formula + "\"}");
    };
    work.good(tall("14"));
    expect_near(work.place("sketch-1").face.plane.origin, {50, 30, 14}, 1e-6);
    work.good(tall("0"));
    EXPECT_TRUE(work.place("sketch-1").lost);
    expect_near(work.place("sketch-1").face.plane.origin, {50, 30, 14}, 1e-6);
    work.good(tall("16"));
    EXPECT_FALSE(work.place("sketch-1").lost);
    EXPECT_FALSE(work.feature("sketch-1").params.contains("lastPlane"));
    work.good(commands::make("delete_part", R"({"part":"part-1"})"));
    EXPECT_TRUE(work.place("sketch-1").lost);
    expect_near(work.place("sketch-1").face.plane.origin, {50, 30, 16}, 1e-6);
}

// A drag of a point leaves the sketch on its face.
TEST(attachment, survives_a_drag) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::extrude("part-1", 100, 60, 10));
    sketch::Sketch drawn;
    drawn.entities = {fixtures::point("point-1", 1, 2)};
    work.good(add_sketch("part-1", on_face("extrude-1", "line-1/side"), drawn));
    work.good(commands::make("drag_sketch", R"({"feature":"sketch-1","entity":"point-1","to":[4,5]})"));
    expect_near(work.place("sketch-1").face.plane.origin, {50, 0, 5}, 1e-6);
}

// R-SKT-007 TC-1
TEST(sketch_offers, sort_faces_by_their_width) {
    const Vec3 above{0, 0, 1};
    EXPECT_EQ(attach::fit_of(sized(533, 51), Made::here, above), Fit::narrow);
    EXPECT_EQ(attach::fit_of(sized(600, 20), Made::inserted, above), Fit::suitable);
    EXPECT_EQ(attach::fit_of(sized(42, 42), Made::here, above), Fit::suitable);
    EXPECT_EQ(attach::fit_of(sized(80, 2.5), Made::inserted, above), Fit::narrow);
    EXPECT_EQ(attach::fit_of(sized(2.5, 80), Made::inserted, above), Fit::narrow);
    EXPECT_EQ(attach::fit_of(sized(24, 3), Made::here, above), Fit::suitable); // exactly at both limits
}

// R-SKT-007 C2
TEST(sketch_offers, sort_faces_by_where_they_look) {
    const auto seen_at = [](double degrees) {
        const double angle = degrees * 3.14159265358979 / 180;
        return attach::fit_of(sized(40, 40), Made::here, {5 * std::sin(angle), 0, 5 * std::cos(angle)});
    };
    EXPECT_EQ(seen_at(60), Fit::suitable);
    EXPECT_EQ(seen_at(79.9), Fit::suitable);
    EXPECT_EQ(seen_at(80.1), Fit::turned_away);
    EXPECT_EQ(seen_at(120), Fit::turned_away);
}

// R-SKT-007 C3 and C4
TEST(sketch_offers, begin_with_the_plane_that_faces_the_viewer) {
    const auto strip = kernel::box(51, 533, 720);
    const auto top = face_where(*strip, true);
    const FaceName name{"extrude-1", "extrude-1/region(line-1,line-2,line-3,line-4)/end"};
    const auto found = attach::offers(*strip, top, name, Made::here, {20, 300, 720}, {0.9, -0.2, 0.3});
    ASSERT_TRUE(found);
    EXPECT_EQ(found->fit, Fit::narrow);
    ASSERT_EQ(found->list.size(), 4U);
    EXPECT_EQ(json::write({found->list[0].attachment}), R"({"offset":20,"plane":"right"})");
    expect_plane(found->list[0].plane, {20, 0, 0}, {1, 0, 0}, {0, 1, 0});
    EXPECT_EQ(json::write({found->list[1].attachment}), R"({"offset":720,"plane":"top"})");
    EXPECT_EQ(json::write({found->list[2].attachment}), R"({"offset":-300,"plane":"front"})");
    expect_plane(found->list[2].plane, {0, 300, 0}, {0, -1, 0}, {1, 0, 0});
    EXPECT_EQ(found->list[3].kind, "face");
}

// R-SKT-007 TC-4 and TC-5
TEST(sketch_offers, touch_a_round_face_at_the_point) {
    const auto shape = cylinder(20, 30);
    const FaceName name{"extrude-1", "extrude-1/circle-1/side"};
    const auto found = attach::offers(shape, face_where(shape, false), name, Made::here, {20, 0, 15}, {1, 0, 0});
    ASSERT_TRUE(found) << found.failure().reason;
    EXPECT_EQ(found->fit, Fit::curved);
    ASSERT_EQ(found->list.size(), 5U);
    EXPECT_EQ(found->list[0].kind, "tangent");
    EXPECT_FALSE(found->list[0].onto);
    expect_plane(found->list[0].plane, {20, 0, 15}, {1, 0, 0}, {0, 1, 0});

    EXPECT_EQ(found->list[1].kind, "projected");
    expect_plane(found->list[1].plane, {20, 0, 15}, {1, 0, 0}, {0, 1, 0});
    ASSERT_TRUE(found->list[1].onto);
    EXPECT_EQ(found->list[1].onto->path, name.path);
    EXPECT_EQ(found->list[2].kind, "plane");

    // A little off the face, as a point of the mesh on the screen is.
    const auto beside = kernel::tangent_plane(shape, face_where(shape, false), {0, 19.9, 4});
    ASSERT_TRUE(beside);
    expect_plane(*beside, {0, 20, 4}, {0, 1, 0}, {1, 0, 0});
}

// What a projected sketch is for is kept with it (R-SKT-007 C8). No document has a round face yet, so a flat one here.
TEST(sketch_offers, are_kept_as_a_projected_sketch) {
    Work work;
    work.good(commands::part("Box"));
    work.good(commands::extrude("part-1", 100, 60, 10));
    const auto sketch = [](const std::string &path) {
        return commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[],"attachment":{"plane":"top"},)"
                                            R"("onto":{"feature":"extrude-1","path":")" + path + R"("}})");
    };
    work.good(sketch("extrude-1/region(line-1,line-2,line-3,line-4)/end"));
    EXPECT_EQ(json::write(work.feature("sketch-1").params.at("onto")),
              R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"})");
    EXPECT_NE(work.run(sketch("extrude-1/circle-1/side")), "ok");
}

// R-SKT-057 C6 and C7: the face that a sketch lies on, in all its pieces, in the model that is shown.
TEST(sketch_faces, are_the_pieces_of_the_face_in_the_shown_model) {
    Work work;
    work.good(commands::part("Plate"));
    work.good(commands::extrude("part-1", 100, 60, 20));
    const auto top = on_face("extrude-1", "region(line-1,line-2,line-3,line-4)/end");
    work.good(add_sketch("part-1", top));                                              // sketch-1
    work.good(add_sketch("part-1", top, fixtures::rectangle(-5, -40, 10, 80)));        // sketch-2, across the plate
    const auto faces = [&](const std::string &sketch, const std::string &before = {}) { return attach::faces_of_sketch(work.model(), sketch, before); };
    ASSERT_EQ(faces("sketch-1").size(), 1U);
    EXPECT_EQ(faces("sketch-1")[0].body, "extrude-1");
    EXPECT_EQ(faces("sketch-1")[0].numbers.size(), 1U);
    work.good(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-2","regions":["line-1+line-2+line-3+line-4"],)"
                                            R"("operation":"cut","body":"extrude-1","reverse":true,"distance":5})"));
    const auto cut = faces("sketch-1");
    ASSERT_EQ(cut.size(), 1U);
    ASSERT_EQ(cut[0].numbers.size(), 2U); // on both sides of the groove, and not its bottom
    double area = 0;
    for (const auto number : cut[0].numbers) {
        const auto shape = core::shape(work.model(), "extrude-1");
        EXPECT_NEAR(kernel::flat_face(**shape, number)->plane.origin.z, 20, 1e-6);
        area += kernel::looks(**shape, kernel::Part::face, {number})->front().size;
    }
    EXPECT_NEAR(area, 90 * 60, 1e-3);
    EXPECT_EQ(faces("sketch-1", "extrude-2")[0].numbers.size(), 1U); // as it is before the cut

    work.good(add_sketch("part-1", R"({"plane":"top","offset":20})")); // in its plane, but on no face
    EXPECT_TRUE(faces("sketch-3").empty());
    work.good(delete_feature("extrude-1"));
    EXPECT_TRUE(work.place("sketch-1").lost);
    EXPECT_TRUE(faces("sketch-1").empty());
}

// The views, as a shell reads them; their answers fit the schema.
TEST(sketch_views, give_the_plane_and_the_offers) {
    const std::unique_ptr<hc_context, decltype(&hc_destroy)> context(hc_create(), &hc_destroy);
    const hc_start start{"print3d", nullptr, "box", nullptr, 0};
    ASSERT_EQ(hc_new_project(context.get(), nullptr, &start), HC_OK) << hc_last_error();
    for (const auto &command : {commands::part("Box"), commands::extrude("part-1", 533, 51, 400),
                                add_sketch("part-1", on_face("extrude-1", "line-2/side"), four_lines())}) {
        // A sketch on a face of the block waits for the rebuild only briefly and is then refused as busy (A-API-1 K5).
        ASSERT_EQ(hc_wait_rebuild(context.get(), 60000), HC_OK) << hc_last_error();
        ASSERT_EQ(hc_execute(context.get(), command.c_str(), nullptr), HC_OK) << hc_last_error();
    }
    ASSERT_EQ(hc_wait_rebuild(context.get(), 60000), HC_OK) << hc_last_error();
    const auto read = [&](const std::string &view, const std::string &args) {
        const char *text = nullptr;
        EXPECT_EQ(hc_query(context.get(), view.c_str(), args.c_str(), &text), HC_OK) << hc_last_error();
        auto value = json::parse(text ? text : "{}").value();
        EXPECT_EQ(schema::check(value, *schema::definition("view:" + view)).value_or(""), "") << text;
        return value;
    };
    const auto word = [](const json::Value &value, const char *name) {
        const auto *found = value.member(name);
        const auto *text = found ? found->as<std::string>() : nullptr;
        return text ? *text : std::string();
    };
    const auto sketch = read("sketch", R"({"sketch":"sketch-1"})");
    EXPECT_EQ(word(sketch, "status"), "ok");
    EXPECT_EQ(word(sketch, "part"), "part-1");
    EXPECT_EQ(sketch.member("entities")->as<json::Array>()->size(), 4U);
    EXPECT_FALSE(word(read("sketch", R"({"sketch":"extrude-1"})"), "problem").empty());

    const auto lies = read("sketch_faces", R"({"sketch":"sketch-1"})");
    ASSERT_EQ(lies.member("bodies")->as<json::Array>()->size(), 1U);
    EXPECT_EQ(word(lies.member("bodies")->as<json::Array>()->front(), "body"), "extrude-1");
    EXPECT_FALSE(word(read("sketch_faces", R"({"sketch":"extrude-1"})"), "problem").empty());
    EXPECT_FALSE(word(read("sketch_faces", R"({"sketch":"sketch-1","before":"extrude-9"})"), "problem").empty());

    int narrow = 0, away = 0, suitable = 0;
    for (int face = 1; face <= 6; ++face) {
        const auto found = read("sketch_face", R"({"body":"extrude-1","at":[10,10,400],"viewer":[0.2,-0.3,0.9],"face":)" +
                                                   std::to_string(face) + "}");
        const auto fit = word(found, "fit");
        const auto offers = found.member("offers")->as<json::Array>()->size();
        EXPECT_EQ(offers, fit == "suitable" ? 1U : 4U);
        narrow += fit == "narrow";
        away += fit == "turned away";
        suitable += fit == "suitable";
    }
    EXPECT_EQ(narrow, 2);   // top and bottom, 533 x 51
    EXPECT_EQ(away, 2);     // back and left
    EXPECT_EQ(suitable, 2); // front and right: 51 x 400 is just within an eighth
    for (const char *args : {R"({"body":"extrude-1","at":[0,0,0],"viewer":[0,0,1],"face":7})",
                             R"({"body":"extrude-9","at":[0,0,0],"viewer":[0,0,1],"face":1})"})
        EXPECT_FALSE(word(read("sketch_face", args), "problem").empty());
}
