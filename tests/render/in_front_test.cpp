// Which parts hide something of the selected ones, and what a click finds when they are drawn see-through (R-VIEW-007, R-VIEW-008).
#include "in_front.h"
#include "meshes.h"
#include "scene.h"

#include "../core/timing.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <ratio>
#include <set>
#include <string>
#include <vector>

namespace {

using render::Body;
using render::Camera;
using render::Cut;
using render::Item;
using render::Kind;
using render::Scene;
using render::Vec3;
using Ids = std::set<std::string>;

constexpr render::Size VIEW{1000, 800};

std::shared_ptr<const Body> block(double x, double y, double z, double width, double depth, double height) {
    return std::make_shared<Body>(meshes::block(x, y, z, width, depth, height).view());
}

Camera looking(double azimuth, double elevation, const Vec3 &centre, double height, bool perspective = true) {
    Camera camera;
    camera.azimuth = azimuth;
    camera.elevation = elevation;
    camera.centre = centre;
    camera.height = height;
    camera.perspective = perspective;
    return camera;
}

render::Placement at(const Vec3 &shift) {
    render::Placement placed;
    placed.shift = shift;
    return placed;
}

/** A table without a top: an apron in front, one at the back, and between them a panel that is lower than they are. */
struct Table {
    Scene scene;
    Camera camera = looking(0, 0, {300, 200, 50}, 500);

    Table() {
        scene.set("front", block(0, 0, 0, 600, 20, 100));
        scene.set("panel", block(100, 190, 20, 400, 20, 60));
        scene.set("back", block(0, 380, 0, 600, 20, 100));
    }
    Ids in_front(Ids selected, Ids before = {}) const { return find_in_front(scene, {camera, VIEW, 1, std::move(selected), std::move(before)}); }
};

std::vector<Item> items(const std::vector<render::Hit> &hits) {
    std::vector<Item> found;
    for (const auto &hit : hits)
        found.push_back(hit.item);
    return found;
}

} // namespace

// trace: R-VIEW-008.C1
TEST(InFront, IsWhatIsBetweenTheEyeAndTheSelection) {
    Table table;
    for (const bool perspective : {true, false}) {
        table.camera.perspective = perspective;
        table.camera.azimuth = 0;
        EXPECT_EQ(table.in_front({"panel"}), Ids{"front"});
        EXPECT_EQ(table.in_front({"front"}), Ids{});
        EXPECT_EQ(table.in_front({"back"}), (Ids{"front", "panel"}));
        EXPECT_EQ(table.in_front({"back", "panel"}), Ids{"front"}); // what is selected is never see-through
        EXPECT_EQ(table.in_front({}), Ids{});
        EXPECT_EQ(table.in_front({"gone"}), Ids{});
        table.camera.azimuth = 180;
        EXPECT_EQ(table.in_front({"panel"}), Ids{"back"});
        table.camera.azimuth = 0;
        table.camera.elevation = 90;
        EXPECT_EQ(table.in_front({"panel"}), Ids{}); // from above all three lie side by side
        table.camera.elevation = 0;
    }
}

// trace: R-VIEW-008.C1
TEST(InFront, CountsWhatIsThinSmallOrFarOut) {
    Table table;
    table.scene.set("wire", block(300, 100, 0, 1.5, 1.5, 100)); // three pixels wide
    EXPECT_EQ(table.in_front({"panel"}), (Ids{"front", "wire"}));
    // Selected, a sheet that is seen from its edge, thinner than a pixel.
    table.scene.set("sheet", block(100, 250, 50, 400, 100, 0.1));
    EXPECT_TRUE(table.in_front({"sheet"}).contains("front"));
    // Both largely outside of the view, and the eye 1.5 mm in front of the front apron.
    table.camera.height = 108;
    EXPECT_TRUE(table.in_front({"panel"}).contains("front"));
    // Within the apron, the eye sees nothing of it but the way out.
    table.camera.height = 102;
    EXPECT_TRUE(table.in_front({"panel"}).contains("front"));
    // Nothing of the panel is in the view.
    table.camera.centre = {-900, 200, 50};
    EXPECT_EQ(table.in_front({"panel"}), Ids{});
}

// trace: R-VIEW-008.C1
TEST(InFront, OnlyTouchingOrBesideIsNotInFront) {
    Scene scene;
    scene.set("low", block(0, 0, 0, 100, 50, 50));
    scene.set("on top", block(0, 0, 50, 100, 50, 50)); // shares a face, and a line on the screen
    scene.set("beside", block(100, -200, 0, 100, 50, 50));
    const Camera front = looking(0, 0, {50, 25, 50}, 300, false);
    EXPECT_EQ(find_in_front(scene, {front, VIEW, 1, {"low"}, {}}), Ids{});
    EXPECT_EQ(find_in_front(scene, {front, VIEW, 1, {"on top"}, {}}), Ids{});
}

// trace: R-VIEW-008.C1
TEST(InFront, GoesByWhatASectionLeavesAndByWherePartsArePlaced) {
    Table table;
    table.scene.set_cut(Cut::through({0, 100, 0}, {0, -1, 0})); // the front apron is cut away
    EXPECT_EQ(table.in_front({"panel"}), Ids{});
    table.scene.set_cut(std::nullopt);

    // One mesh in three places; the middle one is turned by a quarter.
    const auto shared = block(-20, -20, -20, 40, 40, 40);
    Scene scene;
    scene.set("a", shared, at({0, -100, 0}));
    scene.set("b", shared, {{0, -1, 0, 1, 0, 0, 0, 0, 1}, {0, 0, 0}});
    scene.set("c", shared, at({200, -100, 0}));
    EXPECT_EQ(find_in_front(scene, {looking(0, 0, {}, 400), VIEW, 1, {"b"}, {}}), Ids{"a"});
}

// trace: R-VIEW-008.C3
TEST(InFront, DoesNotFlickerWhenTheViewRocksAroundTheLimit) {
    // A post beside the panel, far in front of it: turning the view slides it over the end of the panel.
    Scene scene;
    scene.set("panel", block(0, 0, 0, 200, 20, 100));
    scene.set("post", block(210, -300, 0, 20, 20, 100));
    for (const bool perspective : {true, false}) {
        const auto camera = [&](double azimuth) { return looking(azimuth, 0, {100, 10, 50}, 400, perspective); };
        double limit = -1;
        for (double azimuth = -10; azimuth <= 20 && limit < 0; azimuth += 0.05)
            if (!find_in_front(scene, {camera(azimuth), VIEW, 1, {"panel"}, {}}).empty() !=
                !find_in_front(scene, {camera(azimuth + 0.05), VIEW, 1, {"panel"}, {}}).empty())
                limit = azimuth;
        ASSERT_GE(limit, -10) << "the post never comes over the panel";
        Ids faint;
        int changes = 0;
        for (int step = 0; step < 100; ++step) {
            const double off = 0.5 * (step % 4 == 1 ? 1 : step % 4 == 3 ? -1 : 0);
            const Ids now = find_in_front(scene, {camera(limit + off), VIEW, 1, {"panel"}, faint});
            changes += now != faint;
            faint = now;
        }
        EXPECT_LE(changes, 1);
        // Well away from the limit it is as usual again.
        const bool hides_after = !find_in_front(scene, {camera(limit + 4), VIEW, 1, {"panel"}, {}}).empty();
        EXPECT_EQ(find_in_front(scene, {camera(limit + (hides_after ? -4 : 4)), VIEW, 1, {"panel"}, faint}), Ids{});
    }
}

TEST(InFront, StopsWhenItIsTold) {
    const Table table;
    const std::atomic<bool> stop = true;
    EXPECT_EQ(find_in_front(table.scene, {table.camera, VIEW, 1, {"panel"}, {}}, &stop), Ids{});
}

// trace: R-VIEW-008.C3
TEST(InFront, OfFiveHundredPartsIsQuick) {
    // Balls of 8000 triangles in 25 rows of 20, the last row selected.
    const auto ball = std::make_shared<Body>(meshes::ball(10, 64).view());
    Scene scene;
    Ids selected;
    for (int i = 0; i < 500; ++i) {
        const std::string id = "ball" + std::to_string(i);
        scene.set(id, ball, at({(i % 20) * 22.0, (i / 20) * 22.0, 0}));
        if (i >= 480)
            selected.insert(id);
    }
    const Camera camera = looking(20, 20, {210, 260, 0}, 500);
    Ids found;
    const double best = timing::best_within(50, [&] {
        const auto start = std::chrono::steady_clock::now();
        found = find_in_front(scene, {camera, VIEW, 1, selected, {"ball470"}});
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    });
    std::cout << "500 parts of " << ball->triangles.size() / 3 << " triangles: " << best << " ms, " << found.size() << " in front\n";
    EXPECT_GT(found.size(), 10U);
    EXPECT_LE(best, 50);
}

// trace: R-VIEW-008.C6
TEST(InFront, AClickTakesTheSelectedPartBehindAndOtherwiseTheFaintOne) {
    Table table;
    const auto pick = [&](double x, double y) { return table.scene.pick(table.camera, VIEW, {x, y})->item; };
    const Item panel{"panel", Kind::face, 3}, front{"front", Kind::face, 3}; // 3 is the side that looks to the front
    EXPECT_EQ(pick(500, 400), front);
    table.scene.set_seen_through({false, {"front"}, {"panel"}});
    EXPECT_EQ(pick(500, 400), panel);
    EXPECT_EQ(pick(150, 400), front); // there only the back apron is behind, which is not selected
    // The edges of the panel are found through the apron, those of the apron only where the panel is not behind.
    const auto edge = table.camera.project({300, 190, 80}, VIEW).at;
    EXPECT_EQ(pick(edge.x, edge.y).body, "panel");
    EXPECT_EQ(pick(edge.x, edge.y).kind, Kind::edge);
    table.scene.set_seen_through({});
    EXPECT_EQ(pick(500, 400), front);
}

// trace: R-VIEW-007.C3
TEST(InFront, SeenThroughAllIsFoundFromTheFrontToTheBack) {
    // A closed housing with a round bearing in it.
    Scene scene;
    scene.set("bearing", std::make_shared<Body>(meshes::ball(10, 24).view()));
    scene.set("housing", block(-30, -30, -30, 60, 60, 60));
    const Camera camera = looking(0, 0, {}, 200);
    const auto pick = [&](double x) { return scene.pick(camera, VIEW, {x, 403})->item; };
    EXPECT_EQ(pick(503).body, "housing");
    scene.set_seen_through({true, {}, {}});
    const auto all = items(scene.pick_all(camera, VIEW, {503, 403}));
    ASSERT_EQ(all.size(), 2U); // the back of neither, which would only be seen from inside
    EXPECT_EQ(all[0], (Item{"housing", Kind::face, 3}));
    EXPECT_EQ(all[1].body, "bearing");
    EXPECT_EQ(all[1].kind, Kind::face);
    EXPECT_EQ(pick(503), all[0]);

    // An edge at the back of the housing is found too, which nothing can point at otherwise.
    const auto hidden = camera.project({0, 30, 30}, VIEW).at;
    EXPECT_EQ(scene.pick(camera, VIEW, hidden)->item.kind, Kind::edge);
    scene.set_seen_through({});
    EXPECT_EQ(scene.pick(camera, VIEW, hidden)->item.kind, Kind::face);

    // Opened by a section, the housing shows its far wall from inside.
    scene.set_cut(Cut::through({0, 0, 0}, {0, -1, 0}));
    const auto open = items(scene.pick_all(camera, VIEW, {600, 403}));
    ASSERT_EQ(open.size(), 1U);
    EXPECT_EQ(open[0], (Item{"housing", Kind::face, 5}));
}
