// Joints of woodworking (R-WOOD-005, R-WOOD-006) and the parts that they make longer (R-WOOD-007).
#include "core/attach/attachment.h"
#include "core/kernel/thread.h"
#include "core/print/process.h"
#include "joint_work.h"

#include <algorithm>
#include <cmath>
#include <numbers>

using namespace joint_work;
using params_fixtures::add;
using params_fixtures::edit;
using params_fixtures::id_of;
using params_fixtures::refusal;
using params_fixtures::run;

namespace {

constexpr double NEAR = 0.0005; // in inches

json::Value yes() { return {true}; }

std::size_t joint_count(const core::Session &session) {
    std::size_t count = 0;
    for (const auto &part : session.document().snapshot()->parts)
        for (const auto &feature : part->features)
            count += feature->type == joints::TYPE;
    return count;
}

void expect_size(const Shop &shop, const std::string &body, double x, double y, double z) {
    const auto size = shop.size(body);
    EXPECT_NEAR(size[0], x, NEAR) << body;
    EXPECT_NEAR(size[1], y, NEAR) << body;
    EXPECT_NEAR(size[2], z, NEAR) << body;
}

/** Two sides 24 in apart and a shelf between them, of plywood that is 0.71 in thick. */
struct Shelf {
    std::string left, right, shelf;
    explicit Shelf(Shop &shop, double thick = 0.71)
        : left(shop.board("Side", {-thick, 0, 0}, {thick, 10, 30})), right(shop.board("Side 2", {24, 0, 0}, {thick, 10, 30})),
          shelf(shop.board("Shelf", {0, 0, 12}, {24, 10, thick})) {}
};

} // namespace

// R-WOOD-005 TC-1: C1, C2
TEST(joint, a_dado_changes_both_parts_and_one_undo_takes_it_from_both) {
    Shop shop;
    const Shelf parts(shop);
    const double side = shop.volume(parts.left);
    run(shop, Shop::join("dado", parts.left, parts.shelf));
    run(shop, Shop::join("dado", parts.right, parts.shelf));
    expect_size(shop, parts.shelf, 24.5, 10, 0.71);
    for (const auto &one : {parts.left, parts.right}) {
        EXPECT_NEAR(side - shop.volume(one), 0.71 * 0.25 * 10, 0.001);
        EXPECT_NEAR(shop.overlap(one, parts.shelf), 0, 1e-6);
    }
    ASSERT_TRUE(shop.undo());
    expect_size(shop, parts.shelf, 24.25, 10, 0.71);
    EXPECT_NEAR(shop.volume(parts.right), side, 1e-6);
    // Off and deleted, it leaves both parts too.
    run(shop, command("suppress_steps", {{"features", {json::Array{json::Value{std::string("joint-1")}}}}, {"suppressed", yes()}}));
    expect_size(shop, parts.shelf, 24, 10, 0.71);
    EXPECT_NEAR(shop.volume(parts.left), side, 1e-6);
    ASSERT_TRUE(shop.undo());
    run(shop, command("delete_feature", {{"feature", {std::string("joint-1")}}}));
    expect_size(shop, parts.shelf, 24, 10, 0.71);
    EXPECT_NEAR(shop.volume(parts.left), side, 1e-6);
}

// R-WOOD-005 TC-2: C3, C4
TEST(joint, a_rabbet_and_a_box_joint_at_a_corner) {
    Shop shop;
    const auto first = shop.board("Front", {0, 0, 0}, {0.5, 8, 4});
    const auto second = shop.board("Side", {0.5, 0, 0}, {8, 0.5, 4});
    const double volume = shop.volume(first);
    run(shop, Shop::join("rabbet", first, second));
    EXPECT_NEAR(volume - shop.volume(first), 0.5 * 0.25 * 4, 0.001);
    expect_size(shop, second, 8.25, 0.5, 4);
    EXPECT_NEAR(shop.overlap(first, second), 0, 1e-6);
    ASSERT_TRUE(shop.undo());

    run(shop, Shop::join("box", first, second));
    const double finger = 4.0 / 7;
    EXPECT_NEAR(volume - shop.volume(first), 3 * finger * 0.5 * 0.5, 0.001);
    expect_size(shop, second, 8.5, 0.5, 4);
    EXPECT_NEAR(shop.volume(second), (8 * 4 + 3 * finger * 0.5) * 0.5, 0.001);
    EXPECT_NEAR(shop.overlap(first, second), 0, 1e-6);
    // Fingers of both take turns along the corner.
    for (int i = 0; i < 7; ++i) {
        const auto wood = [&](const std::string &body) {
            const auto cut = kernel::crossings(shop.shape(body), {0.25 * INCH, 0.25 * INCH, (i + 0.5) * finger * INCH}, {0, 1, 0});
            return cut && cut->size() >= 2 && cut->front() < 0;
        };
        EXPECT_EQ(wood(first), i % 2 == 0) << i;
        EXPECT_EQ(wood(second), i % 2 == 1) << i;
    }
    run(shop, command("edit_joint", {{"feature", {std::string("joint-1")}}, {"fingers", {5.0}}}));
    EXPECT_NEAR(volume - shop.volume(first), 2 * 0.8 * 0.5 * 0.5, 0.001);
    EXPECT_NE(refusal(shop, command("edit_joint", {{"feature", {std::string("joint-1")}}, {"fingers", {4.0}}})).find("odd"), std::string::npos);
}

// R-WOOD-005 TC-3: C5, C6
TEST(joint, a_groove_follows_the_thickness_and_the_gap) {
    Shop shop;
    run(shop, add("thick", "0.71 in"));
    const auto side = shop.board("Side", {24, 0, 0}, {0.71, 10, 30}, "thick", "right");
    const auto shelf = shop.board("Shelf", {0, 0, 12}, {24, 10, 0.71}, "thick");
    run(shop, Shop::join("dado", side, shelf));
    const auto groove = [&] { return (10 * 30 * shop.size(side)[0] - shop.volume(side)) / (0.25 * 10); };
    EXPECT_NEAR(groove(), 0.71, NEAR);
    run(shop, edit(id_of(shop.document(), "thick"), "0.75 in"));
    EXPECT_NEAR(groove(), 0.75, NEAR);
    run(shop, command("edit_joint", {{"feature", {std::string("joint-1")}}, {"gap", {std::string("1/32 in")}}}));
    EXPECT_NEAR(groove(), 0.78125, NEAR);
    // From the lower face of the shelf down to the groove, and the same above it.
    const auto walls = kernel::crossings(shop.shape(side), {24.1 * INCH, 5 * INCH, 12 * INCH}, {0, 0, 1});
    ASSERT_TRUE(walls);
    ASSERT_EQ(walls->size(), 4U);
    EXPECT_NEAR((*walls)[1] / INCH, -1.0 / 64, NEAR);
    EXPECT_NEAR((*walls)[2] / INCH, 0.75 + 1.0 / 64, NEAR);
    EXPECT_NE(refusal(shop, command("edit_joint", {{"feature", {std::string("joint-1")}}, {"gap", {std::string("1/8 in")}}})).find("1/16 in"),
              std::string::npos);
    run(shop, command("edit_joint", {{"feature", {std::string("joint-1")}}, {"gap", {std::string("0 in")}}}));
    EXPECT_NEAR(groove(), 0.75, NEAR);
}

// R-WOOD-005 TC-4: C7
TEST(joint, parts_apart_and_grooves_too_deep_are_refused) {
    Shop shop;
    const auto side = shop.board("Side", {-0.71, 0, 0}, {0.71, 10, 30});
    const auto away = shop.board("Away", {0.125, 0, 12}, {24, 10, 0.71});
    const auto shelf = shop.board("Shelf", {0, 0, 20}, {24, 10, 0.71});
    EXPECT_NE(refusal(shop, Shop::join("dado", side, away)).find("The parts don't meet"), std::string::npos);
    EXPECT_NE(refusal(shop, Shop::join("dado", side, shelf, {{"depth", {std::string("0.68 in")}}})).find("1/16 in"), std::string::npos);
    EXPECT_EQ(joint_count(shop), 0U);
    EXPECT_NE(refusal(shop, Shop::join("box", side, shelf)), "") << "not at a corner";
    EXPECT_NE(refusal(shop, Shop::join("dado", side, side)), "");
    run(shop, Shop::join("dado", side, shelf));
    EXPECT_NE(refusal(shop, Shop::join("dowel", shelf, side)).find("already joined"), std::string::npos);
}

// R-WOOD-006 TC-1: C1, C2, C3, C7, and R-WOOD-007 TC-1
TEST(joint, a_table_frame_gets_eight_mortise_and_tenon_joints_in_one_step) {
    Shop shop;
    const Table table(shop);
    const double leg = shop.volume(table.legs[0]);
    run(shop, Shop::join("tenon", table.legs[0], table.aprons[0], {{"all", yes()}}));
    EXPECT_EQ(joint_count(shop), 8U);
    expect_size(shop, table.aprons[0], 39.5, 0.75, 4);
    expect_size(shop, table.aprons[1], 39.5, 0.75, 4);
    expect_size(shop, table.aprons[2], 0.75, 17.5, 4);
    expect_size(shop, table.aprons[3], 0.75, 17.5, 4);
    for (const auto &one : table.aprons)
        EXPECT_NEAR(shop.volume(one), (one == table.aprons[0] || one == table.aprons[1] ? 37.5 : 15.5) * 3 + 2 * 0.25 * 3.5, 0.001);
    for (const auto &one : table.legs) {
        EXPECT_NEAR(leg - shop.volume(one), 2 * 0.25 * 3.5 * 1, 0.001);
        for (const auto &apron : table.aprons)
            EXPECT_NEAR(shop.overlap(one, apron), 0, 1e-6);
    }
    EXPECT_EQ(shop.note(table.aprons[0]), "+1 in tenon, 2 ends");
    EXPECT_EQ(shop.note(table.aprons[0], "text"), "39 1/2 in");
    EXPECT_EQ(shop.note(table.aprons[2], "text"), "17 1/2 in");
    EXPECT_EQ(shop.note(table.legs[0]), "");
    EXPECT_EQ(shop.view("joints").member("parts")->as<json::Array>()->size(), 4U);
    ASSERT_TRUE(shop.undo());
    EXPECT_EQ(joint_count(shop), 0U);
    expect_size(shop, table.aprons[0], 37.5, 0.75, 4);
}

// R-WOOD-006 TC-2: C4
TEST(joint, mortises_that_meet_are_told_with_the_names_of_both_joints) {
    Shop shop;
    const Table table(shop);
    run(shop, Shop::join("tenon", table.legs[0], table.aprons[0], {{"all", yes()}}));
    for (const auto &one : *shop.view("joints").member("joints")->as<json::Array>())
        EXPECT_EQ(one.member("check"), nullptr);
    run(shop, command("edit_joint", {{"feature", {std::string("joint-1")}}, {"length", {std::string("1 3/4 in")}}, {"all", yes()}}));
    std::vector<std::string> legs;
    const auto view = shop.view("joints");
    for (const auto &one : *view.member("joints")->as<json::Array>())
        if (const auto *check = one.member("check")) {
            legs.push_back(*one.member("first")->as<std::string>());
            EXPECT_NE(check->as<std::string>()->find(*one.member("name")->as<std::string>()), std::string::npos);
            EXPECT_NE(check->as<std::string>()->find(" and Mortise and tenon "), std::string::npos) << *check->as<std::string>();
        }
    std::ranges::sort(legs);
    auto wanted = table.legs;
    std::ranges::sort(wanted);
    EXPECT_EQ(legs, wanted);
}

// R-WOOD-006 TC-3: C5
TEST(joint, dowel_holes_are_in_line_in_both_parts) {
    Shop shop;
    const auto side = shop.board("Side", {-1.5, 0, 0}, {1.5, 14, 30});
    const auto shelf = shop.board("Shelf", {0, 0, 12}, {24, 14, 0.75});
    const double before = shop.volume(shelf);
    run(shop, Shop::join("dowel", side, shelf));
    const double hole = std::numbers::pi * 0.375 * 0.375 / 4;
    EXPECT_NEAR(before - shop.volume(shelf), 3 * hole, 0.001);
    EXPECT_NEAR(1.5 * 14 * 30 - shop.volume(side), 3 * hole, 0.001);
    expect_size(shop, shelf, 24, 14, 0.75);
    for (const double y : {1.0, 7.0, 13.0}) {
        // Along the axis of each: 1 in deep to both sides of the joint.
        const auto in_side = kernel::crossings(shop.shape(side), {0, y * INCH, 12.375 * INCH}, {1, 0, 0});
        const auto in_shelf = kernel::crossings(shop.shape(shelf), {0, y * INCH, 12.375 * INCH}, {1, 0, 0});
        ASSERT_TRUE(in_side && in_shelf);
        EXPECT_NEAR(in_side->back() / INCH, -1, NEAR) << y;
        EXPECT_NEAR(in_shelf->front() / INCH, 1, NEAR) << y;
    }
    const auto view = shop.view("joints");
    const auto &hardware = *view.member("joints")->as<json::Array>()->front().member("hardware");
    EXPECT_EQ(*hardware.member("count")->as<double>(), 3);
    EXPECT_NEAR(*hardware.member("diameter")->as<double>() / INCH, 0.375, NEAR);
    EXPECT_TRUE(view.member("parts")->as<json::Array>()->empty());
}

// R-WOOD-006 TC-3: C6
TEST(joint, pocket_holes_lean_15_degrees_and_bring_their_screws) {
    Shop shop;
    const auto side = shop.board("Side", {-1.5, 0, 0}, {1.5, 14, 30});
    const auto shelf = shop.board("Shelf", {0, 0, 12}, {24, 14, 0.75});
    run(shop, Shop::join("pocket", side, shelf));
    const auto all = joints::worked(*shop.document().snapshot());
    ASSERT_EQ(all.size(), 1U);
    ASSERT_TRUE(all.front().layout);
    EXPECT_EQ(all.front().layout->fasteners, 3U);
    std::vector<double> places;
    for (const auto &piece : all.front().layout->pieces) {
        const kernel::Vec3 way{piece.to.x - piece.from.x, piece.to.y - piece.from.y, piece.to.z - piece.from.z};
        EXPECT_NEAR(std::atan2(std::abs(way.z), std::abs(way.x)) * 180 / std::numbers::pi, 15, 0.01);
        EXPECT_NEAR(way.y, 0, 1e-9);
        if (piece.part.starts_with("pocket"))
            places.push_back(piece.from.y / INCH);
    }
    std::ranges::sort(places);
    ASSERT_EQ(places.size(), 3U);
    EXPECT_NEAR(places[0], 1, NEAR);
    EXPECT_NEAR(places[1], 7, NEAR);
    EXPECT_NEAR(places[2], 13, NEAR);
    EXPECT_LT(shop.volume(shelf), 24 * 14 * 0.75 - 0.1);
    // The screws: a bought body with three solids, in the parts list and not in what is made.
    const auto model = shop.document().snapshot();
    const auto screws = [&](core::print::Output output) {
        return std::ranges::count_if(core::print::bodies_for(*model, output), [](const auto &body) { return body.id.starts_with("joint-1"); });
    };
    EXPECT_EQ(screws(core::print::Output::parts_list), 1);
    EXPECT_EQ(screws(core::print::Output::files), 0);
    EXPECT_EQ(kernel::measure(shop.shape("joint-1"))->solids, 3);
    const auto view = shop.view("joints");
    const auto &hardware = *view.member("joints")->as<json::Array>()->front().member("hardware");
    EXPECT_EQ(*hardware.member("what")->as<std::string>(), "screw");
    EXPECT_EQ(*hardware.member("count")->as<double>(), 3);
    EXPECT_NEAR(*hardware.member("length")->as<double>() / INCH, 1.25, NEAR);
}

// R-WOOD-006 TC-4: C8
TEST(joint, a_hole_that_leaves_too_little_wood_is_refused) {
    Shop shop;
    const auto side = shop.board("Side", {-0.75, 0, 0}, {0.75, 14, 30});
    const auto shelf = shop.board("Shelf", {0, 0, 12}, {24, 14, 0.75});
    EXPECT_NE(refusal(shop, Shop::join("dowel", side, shelf, {{"depth", {std::string("11/16 in")}}})).find("1/8 in"), std::string::npos);
    EXPECT_NE(refusal(shop, Shop::join("tenon", side, shelf, {{"length", {std::string("11/16 in")}}})).find("1/8 in"), std::string::npos);
    // The usual inch does not fit into 3/4 in: a new joint starts with what does.
    run(shop, Shop::join("dowel", side, shelf));
    EXPECT_NEAR(params_fixtures::setting(shop.document(), "joint-1", "depth") / INCH, 0.625, NEAR);
}

// R-WOOD-007 TC-1: C1, C3, C4
TEST(joint, the_note_of_a_shelf_in_one_dado) {
    Shop shop;
    const Shelf parts(shop);
    run(shop, Shop::join("dado", parts.left, parts.shelf));
    EXPECT_EQ(shop.note(parts.shelf), "+1/4 in dado");
    EXPECT_EQ(shop.note(parts.shelf, "text"), "24 1/4 in");
    run(shop, Shop::join("tenon", parts.right, parts.shelf, {{"length", {std::string("1/2 in")}}}));
    EXPECT_EQ(shop.note(parts.shelf), "+1/4 in dado, +1/2 in tenon");
}

// SCR-WOOD-03 E1, E2, E4, S2: what the window shows before the joint is made.
TEST(joint, the_preview_picks_the_parts_and_tells_what_fits) {
    Shop shop;
    const Table table(shop);
    const auto list = [](std::vector<std::string> ids) {
        json::Array all;
        for (auto &id : ids)
            all.push_back({std::move(id)});
        return json::Value{std::move(all)};
    };
    // Picked the wrong way round: the leg still gets the mortise.
    auto seen = shop.view("joint_preview", {json::Object{{"parts", list({table.aprons[0], table.legs[0]})}, {"kind", {std::string("tenon")}}}});
    EXPECT_EQ(*seen.member("first")->as<std::string>(), table.legs[0]);
    EXPECT_EQ(*seen.member("second")->as<std::string>(), table.aprons[0]);
    EXPECT_EQ(*seen.member("like")->as<double>(), 8);
    EXPECT_NEAR(*seen.member("sizes")->member("thickness")->as<double>() / INCH, 0.25, NEAR);
    EXPECT_NEAR(*seen.member("sizes")->member("length")->as<double>() / INCH, 1, NEAR);
    EXPECT_EQ(seen.member("pieces")->as<json::Array>()->size(), 2U);
    EXPECT_NE(seen.member("swap"), nullptr);
    for (const auto &one : *seen.member("kinds")->as<json::Array>())
        if (*one.member("kind")->as<std::string>() == "box")
            EXPECT_EQ(*one.member("reason")->as<std::string>(), "A box joint needs two parts that meet at a corner.");
    EXPECT_EQ(joint_count(shop), 0U) << "nothing is made";
    seen = shop.view("joint_preview", {json::Object{{"parts", list({table.legs[0], table.legs[1]})}}});
    EXPECT_NE(seen.member("problem"), nullptr);
    EXPECT_EQ(seen.member("first"), nullptr);
    // One that is there is seen with other sizes.
    run(shop, Shop::join("tenon", table.legs[0], table.aprons[0], {{"all", yes()}}));
    seen = shop.view("joint_preview", {json::Object{{"feature", {std::string("joint-1")}}, {"length", {std::string("1 1/2 in")}}, {"all", yes()}}});
    EXPECT_EQ(seen.member("problem"), nullptr) << json::write(seen);
    EXPECT_EQ(*seen.member("like")->as<double>(), 8);
    EXPECT_EQ(*seen.member("joints")->as<double>(), 8);
    EXPECT_EQ(seen.member("parts")->as<json::Array>()->size(), 4U);
}

// A joint opened again that becomes another kind gets the name of that kind, unless somebody gave it one.
TEST(joint, another_kind_brings_its_own_name) {
    Shop shop;
    const Table table(shop);
    run(shop, Shop::join("tenon", table.legs[0], table.aprons[0]));
    const auto name = [&] { return core::attach::feature_of(*shop.document().snapshot(), "joint-1")->name; };
    const auto become = [&](const std::string &kind) {
        const json::Object settings{{"kind", {kind}}, {"first", {table.legs[0]}}, {"second", {table.aprons[0]}}};
        run(shop, joint_work::command("replace_step", {{"feature", {std::string("joint-1")}}, {"type", {std::string("joint")}}, {"settings", {settings}}}));
    };
    EXPECT_EQ(name(), "Mortise and tenon 1");
    become("dowel");
    EXPECT_EQ(name(), "Dowels 1");
    run(shop, joint_work::command("rename_feature", {{"feature", {std::string("joint-1")}}, {"name", {std::string("Dowel of the front")}}}));
    become("tenon");
    EXPECT_EQ(name(), "Dowel of the front");
}

// R-WOOD-005 C1, C6: saved and opened again, all is as it was.
TEST(joint, a_saved_project_has_the_same_joints) {
    Shop shop;
    const Shelf parts(shop);
    run(shop, Shop::join("dado", parts.left, parts.shelf, {{"gap", {std::string("1/64 in")}}}));
    auto read = core::read(core::write(*shop.document().snapshot()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    const Shop opened(std::get<core::Model>(std::move(read)));
    expect_size(opened, parts.shelf, 24.25, 10, 0.71);
    EXPECT_NEAR(opened.volume(parts.left), shop.volume(parts.left), 1e-9);
}
