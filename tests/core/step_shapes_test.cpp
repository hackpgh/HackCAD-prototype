// The view `step_shapes` (R-HIST-011, R-HIST-012): the shape of a part after each step, the faces a step made or changed, and a key
// that changes only when the picture of the step would.
#include "core/attach/attachment.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"
#include "hackcad/hc_api.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <thread>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "sketch_fixtures.h"

namespace {

struct Work : commands::Work {
    std::string sketch(const sketch::Sketch &drawn) {
        const json::Value shapes{sketch::to_json(drawn)};
        return run(commands::make("add_sketch", R"({"part":"part-1","entities":)" + json::write(*shapes.member("entities")) +
                                                    R"(,"constraints":)" + json::write(*shapes.member("constraints")) + "}"));
    }
    std::string region(const std::string &id) const {
        const auto read = sketch::from_json(core::attach::feature_of(model(), id)->params);
        const auto found = sketch::regions(std::get<sketch::Sketch>(read)).list;
        return std::min_element(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.area < b.area; })->name;
    }
    std::string block(double width, double depth, double height) {
        return run(commands::make("add_extrude", R"({"part":"part-1","width":)" + std::to_string(width) + R"(,"depth":)" +
                                                     std::to_string(depth) + R"(,"distance":)" + std::to_string(height) + "}"));
    }
    std::string cut(const std::string &sketch, double depth) {
        return run(commands::make("add_extrude", R"({"part":"part-1","sketch":")" + sketch + R"(","regions":[")" + region(sketch) +
                                                     R"("],"operation":"cut","distance":)" + std::to_string(depth) + "}"));
    }
    std::string join(const std::string &sketch, double height) {
        return run(commands::make("add_extrude", R"({"part":"part-1","sketch":")" + sketch + R"(","regions":[")" + region(sketch) +
                                                     R"("],"operation":"join","distance":)" + std::to_string(height) + "}"));
    }
    std::string depth(const std::string &extrude, double distance) {
        return run(commands::make("edit_extrude", R"({"feature":")" + extrude + R"(","distance":)" + std::to_string(distance) + "}"));
    }
    json::Value shapes() const {
        const auto read = core::apart_views().at("step_shapes");
        return read(model(), *json::parse(R"({"part":"part-1"})"), {});
    }
    std::vector<std::string> keys() const {
        std::vector<std::string> all;
        const auto read = shapes();
        for (const auto &step : *read.member("steps")->as<json::Array>())
            all.push_back(*step.member("key")->as<std::string>());
        return all;
    }
};

const json::Value &step(const json::Value &shapes, std::size_t k) { return (*shapes.member("steps")->as<json::Array>())[k]; }

std::vector<double> numbers(const json::Value &list) {
    std::vector<double> all;
    for (const auto &one : *list.as<json::Array>())
        all.push_back(*one.as<double>());
    return all;
}

// Seven steps of a block: three pockets cut into its underside, each from a sketch of its own.
void seven_steps(Work &work) {
    work.good(commands::part("Box"));
    ASSERT_EQ(work.block(40, 40, 20), "ok");                           // extrude-1
    ASSERT_EQ(work.sketch(fixtures::rectangle(5, 5, 6, 6)), "ok");     // sketch-1
    ASSERT_EQ(work.sketch(fixtures::rectangle(20, 5, 6, 6)), "ok");    // sketch-2
    ASSERT_EQ(work.cut("sketch-1", 2), "ok");                          // extrude-2
    ASSERT_EQ(work.cut("sketch-2", 3), "ok");                          // extrude-3
    ASSERT_EQ(work.sketch(fixtures::rectangle(5, 20, 6, 6)), "ok");    // sketch-3
    ASSERT_EQ(work.cut("sketch-3", 4), "ok");                          // extrude-4
}

} // namespace

// R-HIST-011 TC-1, C4: a change of the fourth step changes the keys of it and of the steps after it, and of no step before it.
TEST(step_shapes, keys_follow_a_change) {
    Work work;
    seven_steps(work);
    const auto before = work.keys();
    ASSERT_EQ(before.size(), 7u);
    EXPECT_EQ(work.keys(), before) << "the same model gives the same keys";
    ASSERT_EQ(work.depth("extrude-2", 1.5), "ok");
    const auto after = work.keys();
    ASSERT_EQ(after.size(), 7u);
    for (std::size_t k = 0; k < 7; ++k)
        EXPECT_EQ(after[k] == before[k], k < 3) << "step " << k + 1;
}

// R-HIST-011 C3: the faces a step made or changed: all of a new block; a pocket's own faces and the face it was cut into.
TEST(step_shapes, changed_faces) {
    Work work;
    seven_steps(work);
    const auto shapes = work.shapes();
    const auto &first = *step(shapes, 0).member("bodies")->as<json::Array>();
    ASSERT_EQ(first.size(), 1u);
    EXPECT_EQ(numbers(*first[0].member("changed")), (std::vector<double>{1, 2, 3, 4, 5, 6})) << "a new body is all made";
    const auto &pocket = *step(shapes, 3).member("bodies")->as<json::Array>();
    ASSERT_EQ(pocket.size(), 1u);
    const auto changed = numbers(*pocket[0].member("changed"));
    const auto &makers = *pocket[0].member("makers")->as<json::Array>();
    ASSERT_EQ(makers.size(), 11u) << "6 of the block and 5 of the pocket";
    std::size_t own = 0;
    for (std::size_t i = 0; i < makers.size(); ++i)
        if (*makers[i].as<std::string>() == "extrude-2") {
            ++own;
            EXPECT_NE(std::find(changed.begin(), changed.end(), double(i + 1)), changed.end()) << "face " << i + 1;
        }
    EXPECT_EQ(own, 5u);
    EXPECT_EQ(changed.size(), 6u) << "and the underside, which is smaller now";
    const auto &sketch = *step(shapes, 1).member("bodies")->as<json::Array>();
    EXPECT_TRUE(numbers(*sketch[0].member("changed")).empty()) << "a sketch changes no face";
    EXPECT_EQ(json::write(*sketch[0].member("shape")), json::write(*first[0].member("shape")));
}

// R-HIST-011 C7: a failed step shows the part as last built, and those after it wait for it; the steps after the rollback bar are
// there too.
TEST(step_shapes, failed_waiting_and_after_the_bar) {
    Work work;
    seven_steps(work);
    ASSERT_EQ(work.run(commands::make("roll_back", R"({"part":"part-1","at":"extrude-2"})")), "ok");
    ASSERT_EQ(work.run(commands::make("edit_extrude", R"({"feature":"extrude-2","offset":-50})")), "ok"); // far from the block
    const auto shapes = work.shapes();
    ASSERT_EQ(shapes.member("steps")->as<json::Array>()->size(), 7u) << "the bar does not hide steps";
    EXPECT_EQ(*step(shapes, 3).member("state")->as<std::string>(), "failed");
    EXPECT_TRUE(step(shapes, 3).member("reason"));
    EXPECT_EQ(*step(shapes, 4).member("state")->as<std::string>(), "not_built");
    EXPECT_EQ(*step(shapes, 4).member("waitsFor")->as<std::string>(), "Extrude 2");
    const auto shape = [&](std::size_t k) { return json::write(*(*step(shapes, k).member("bodies")->as<json::Array>())[0].member("shape")); };
    EXPECT_EQ(shape(3), shape(0)) << "the last built state";
    EXPECT_EQ(shape(6), shape(0));
    EXPECT_NE(json::write(*step(shapes, 3).member("key")), json::write(*step(shapes, 2).member("key")));
}

// The meshes of the shapes come on any thread, without a context, and as the view names them.
TEST(step_shapes, meshes_by_key) {
    Work work;
    seven_steps(work);
    const auto shapes = work.shapes();
    const auto key = *(*step(shapes, 6).member("bodies")->as<json::Array>())[0].member("shape")->as<std::string>();
    const hc_mesh *mesh = nullptr;
    std::thread([&] { EXPECT_EQ(hc_fetch_shape_mesh(key.c_str(), 0.05, 12, &mesh), HC_OK) << hc_last_error(); }).join();
    ASSERT_TRUE(mesh);
    EXPECT_GT(mesh->triangle_count, 0u);
    hc_free_mesh(mesh);
    EXPECT_EQ(hc_fetch_shape_mesh(std::string(64, '0').c_str(), 0.05, 12, &mesh), HC_NOT_FOUND);
    EXPECT_EQ(hc_fetch_shape_mesh("not a key", 0.05, 12, &mesh), HC_BAD_ARGUMENT);
    EXPECT_FALSE(mesh);
}
