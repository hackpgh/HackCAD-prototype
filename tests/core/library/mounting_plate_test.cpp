// A plate that carries several modules (R-ELEC-024).
#include <cmath>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "core/electronics/modules.h"
#include "core/electronics/mounting_plate.h"
#include "core/electronics/standoffs.h"
#include "core/library/part.h"
#include "insert_work.h"
#include "plain_module.h"

namespace {

using namespace insert_work;
namespace electronics = core::electronics;

constexpr double NEAR = 1e-6;

struct Desk : Work {
    std::vector<std::string> modules;

    void put(const std::string &file, double x, double y = 0, double z = 0) {
        EXPECT_EQ("ok", insert(file, place(x, y, z)));
        modules.push_back(model().parts.back()->features.back()->id);
    }
    std::string listed() const {
        std::string all;
        for (const auto &one : modules)
            all += (all.empty() ? "\"" : ",\"") + one + "\"";
        return "\"modules\":[" + all + "]";
    }
    std::string make(const std::string &more = "") { return run(commands::make("add_mounting_plate", "{" + listed() + (more.empty() ? "" : "," + more) + "}")); }
    std::string change(const std::string &more) { return run(commands::make("edit_mounting_plate", R"({"feature":"mounting_plate-1",)" + more + "}")); }
    electronics::Module at(std::size_t i) const { return electronics::module_of(model(), *core::attach::feature_of(model(), modules[i])).value(); }
    electronics::MountingPlate plate() const { return electronics::plate_of(model(), *core::attach::feature_of(model(), "mounting_plate-1")).value(); }
    double height_at(double x, double y) const { return 90 - first_material("mounting_plate-1", x, y, 90).value_or(-1); }
};

const std::string SMALL = recipes::plain_module(true, 30, 20, 2.7, 3);

std::string place_only(double x, double y, double z) { return place(x, y, z); }

} // namespace

// R-ELEC-024 TC-1
TEST(mounting_plate, pushes_two_modules_apart_and_fits_the_plate) {
    Desk desk;
    desk.put(SMALL, 0);
    desk.put(SMALL, 30.5);
    EXPECT_EQ("ok", desk.make());
    EXPECT_NEAR(desk.at(0).at.shift.x, -0.75, NEAR);
    EXPECT_NEAR(desk.at(1).at.shift.x, 31.25, NEAR);
    EXPECT_NEAR(desk.at(0).at.shift.y, 0, NEAR);
    const auto size = desk.measures("mounting_plate-1");
    EXPECT_NEAR(size.high.x - size.low.x, 68, 1e-3);
    EXPECT_NEAR(size.high.y - size.low.y, 26, 1e-3);
    EXPECT_NEAR(size.high.z - size.low.z, 3 + electronics::STANDOFF, 1e-3);
    int stands = 0;
    for (std::size_t i = 0; i < 2; ++i) {
        const auto module = desk.at(i);
        stands += static_cast<int>(electronics::stands_of(module));
        EXPECT_NEAR(module.at.shift.z + module.seat(), 8, NEAR);
        for (const auto &hole : module.holes) {
            const double x = module.at.shift.x + hole.at.x, y = module.at.shift.y + hole.at.y;
            const auto fixing = electronics::fixing_for(hole.size).value();
            EXPECT_NEAR(desk.height_at(x + (fixing.outside + fixing.insert) / 4, y), 8, 1e-3);
            EXPECT_LT(desk.height_at(x, y), 8 - fixing.insert_length + 1e-3); // open for the insert
        }
    }
    EXPECT_EQ(stands, 8);
    EXPECT_NEAR(desk.height_at(15.25, 0), 3, 1e-3);
    EXPECT_EQ(eval::body_in(eval::plan_of(desk.model()), "mounting_plate-1")->steps.front().references.at("process"), "print");
}

TEST(mounting_plate, keeps_the_order_of_three_modules_in_a_row) {
    Desk desk;
    for (const double x : {0.0, 20.0, 45.0})
        desk.put(SMALL, x, x / 20);
    EXPECT_EQ("ok", desk.make());
    double moved = 0;
    for (std::size_t i = 0; i + 1 < 3; ++i) {
        const auto one = electronics::covered(desk.at(i)), next = electronics::covered(desk.at(i + 1));
        EXPECT_GE(next.low.x - one.high.x, 2 - NEAR);
        moved += desk.at(i).at.shift.x;
    }
    EXPECT_NEAR(moved + desk.at(2).at.shift.x, 65, NEAR); // moving as little as possible keeps the middle of the row
}

// R-ELEC-024 TC-2
TEST(mounting_plate, follows_a_module_that_is_moved) {
    Desk desk;
    desk.put(SMALL, 0);
    desk.put(SMALL, 32);
    EXPECT_EQ("ok", desk.make());
    const auto module = desk.at(1);
    EXPECT_EQ("ok", desk.edit(desk.modules[1], place_only(module.at.shift.x + 10, module.at.shift.y, module.at.shift.z)));
    const auto size = desk.measures("mounting_plate-1");
    EXPECT_NEAR(size.high.x - size.low.x, 78, 1e-3);
    const auto now = desk.at(1);
    const auto fixing = electronics::fixing_for(now.holes[0].size).value();
    EXPECT_NEAR(desk.height_at(now.at.shift.x + now.holes[0].at.x + (fixing.outside + fixing.insert) / 4, now.at.shift.y + now.holes[0].at.y), 8, 1e-3);
}

TEST(mounting_plate, refuses_a_typed_size_that_is_too_small) {
    Desk desk;
    desk.put(SMALL, 0);
    desk.put(SMALL, 32);
    EXPECT_NE(desk.make(R"("length":"50 mm","width":"26 mm")").find("68 × 26 mm"), std::string::npos);
    EXPECT_EQ("ok", desk.make());
    EXPECT_NE(desk.change(R"("length":"50 mm","width":"26 mm")").find("68 × 26 mm"), std::string::npos);
    EXPECT_EQ("ok", desk.change(R"("length":"90 mm","width":"40 mm")"));
    EXPECT_NEAR(desk.plate().box().length(), 90, NEAR);
    EXPECT_EQ("ok", desk.change(R"("fitted":true)"));
    EXPECT_NEAR(desk.plate().box().length(), 68, NEAR);
}

TEST(mounting_plate, needs_modules_that_are_there_and_lie_flat) {
    Desk desk;
    EXPECT_EQ(desk.run(commands::make("add_mounting_plate", R"({"modules":[]})")), electronics::NO_MODULES);
    desk.put(SMALL, 0);
    EXPECT_EQ("ok", desk.make());
    EXPECT_EQ("ok", desk.run(commands::make("delete_feature", R"({"feature":")" + desk.modules[0] + "\"}")));
    EXPECT_FALSE(desk.body("mounting_plate-1").up_to_date);
}

TEST(mounting_plate, moves_by_hand_are_kept_apart_too) {
    Desk desk;
    desk.put(SMALL, 0);
    desk.put(SMALL, 32);
    EXPECT_EQ("ok", desk.make());
    EXPECT_EQ("ok", desk.change(R"("nudges":{")" + desk.modules[1] + R"(":[5,0]})"));
    EXPECT_NEAR(desk.at(1).at.shift.x, 37, NEAR);
    EXPECT_EQ("ok", desk.change(R"("nudges":{")" + desk.modules[1] + R"(":[-6,0]})"));
    EXPECT_NEAR(electronics::covered(desk.at(1)).low.x - electronics::covered(desk.at(0)).high.x, 2, NEAR);
    EXPECT_EQ("ok", desk.change(R"("standoff":"8 mm","fixing":"screw")"));
    EXPECT_NEAR(desk.at(0).at.shift.z + desk.at(0).seat(), 11, NEAR);
}

// Every module of the library stands on a plate without cutting into it.
TEST(mounting_plate, carries_every_module_of_the_library) {
    for (const auto &part : library::builtin_library().parts) {
        if (!part.electronic || !part.electronic->board)
            continue;
        SCOPED_TRACE(part.id);
        Desk desk;
        desk.put(part.text, 0);
        EXPECT_EQ("ok", desk.make());
        const auto gap = kernel::gap(desk.shape("mounting_plate-1"), desk.shape(desk.modules[0]));
        ASSERT_TRUE(gap);
        EXPECT_NEAR(*gap, 0, 1e-4);
        const auto common = kernel::combine(kernel::Boolean::intersect, desk.shape("mounting_plate-1"), desk.shape(desk.modules[0]));
        if (common)
            EXPECT_NEAR(library_work::measures(*common).volume, 0, 1e-3);
    }
}
