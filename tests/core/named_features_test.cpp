// Project ▸ From part: R-SKT-037 TC-2 and TC-3, and the views named_features and feature_edges.
#include "core/attach/named_features.h"
#include "core/json.h"
#include "core/model.h"
#include "core/sketch/sketch.h"
#include "hackcad/hc_api.h"

#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "sketch_fixtures.h"

using namespace core;

namespace {

std::shared_ptr<const Feature> step(const std::string &id, const std::string &type, const std::string &name, json::Object params = {}) {
    return std::make_shared<const Feature>(Feature{id, type, name, std::move(params)});
}

json::Value positions(int count) {
    json::Array all;
    for (int i = 0; i < count; ++i)
        all.push_back({json::Array{{static_cast<double>(10 * i)}, {0.0}}});
    return {std::move(all)};
}

std::vector<std::string> labels(const std::vector<attach::NamedFeature> &list) {
    std::vector<std::string> all;
    for (const auto &one : list)
        all.push_back(one.label);
    return all;
}

// A project through the C API, as the window has it.
struct Api {
    std::unique_ptr<hc_context, decltype(&hc_destroy)> context{hc_create(), &hc_destroy};

    Api() { EXPECT_EQ(hc_new(context.get()), HC_OK); }
    std::string run(const std::string &command) {
        EXPECT_EQ(hc_wait_rebuild(context.get(), 60000), HC_OK);
        if (hc_execute(context.get(), command.c_str(), nullptr) == HC_OK)
            return "ok";
        return hc_last_error();
    }
    void good(const std::string &command) { EXPECT_EQ(run(command), "ok") << command; }
    json::Value view(const std::string &name, const std::string &args) {
        const char *text = nullptr;
        EXPECT_EQ(hc_wait_rebuild(context.get(), 60000), HC_OK);
        EXPECT_EQ(hc_query(context.get(), name.c_str(), args.c_str(), &text), HC_OK) << hc_last_error();
        return json::parse(text ? text : "{}").value();
    }
    // The names of all regions of a sketch, as a list.
    std::string regions(const std::string &sketch) {
        std::string names;
        const auto read = view("sketch", R"({"sketch":")" + sketch + "\"}");
        for (const auto &region : *read.member("regions")->as<json::Array>())
            names += (names.empty() ? "\"" : ",\"") + *region.member("name")->as<std::string>() + "\"";
        return "[" + names + "]";
    }
    // The entities of a sketch of one kind.
    std::vector<json::Value> entities(const std::string &sketch, const std::string &kind) {
        std::vector<json::Value> found;
        const auto read = view("sketch", R"({"sketch":")" + sketch + "\"}");
        for (const auto &entity : *read.member("entities")->as<json::Array>())
            if (*entity.member("kind")->as<std::string>() == kind)
                found.push_back(entity);
        return found;
    }
};

// A sketch on the plane of the part, as add_sketch takes it.
std::string add_sketch(const sketch::Sketch &drawn) {
    const json::Value shapes{sketch::to_json(drawn)};
    return commands::make("add_sketch", R"({"part":"part-1","entities":)" + json::write(*shapes.member("entities")) + R"(,"constraints":)" +
                                            json::write(*shapes.member("constraints")) + "}");
}

std::string project_feature(const std::string &sketch, const std::string &feature, bool on) {
    return commands::make("project_feature", R"({"feature":")" + sketch + R"(","named":")" + feature + R"(","on":)" + (on ? "true" : "false") + "}");
}

// An X beam 80 x 20 x 10 with four end holes of 5 cut through it, named "End holes", and an empty third sketch.
void beam(Api &api) {
    api.good(commands::part("X beam"));
    api.good(add_sketch(fixtures::rectangle(0, 0, 80, 20)));
    api.good(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":)" + api.regions("sketch-1") + R"(,"distance":10})"));
    sketch::Sketch holes;
    for (const auto x : {5.0, 75.0})
        for (const auto y : {5.0, 15.0})
            holes.entities.push_back(fixtures::circle("circle-" + std::to_string(holes.entities.size() + 1), x, y, 2.5));
    api.good(add_sketch(holes));
    api.good(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-2","regions":)" + api.regions("sketch-2") + R"(,"distance":10,"operation":"cut"})"));
    api.good(commands::make("rename_feature", R"({"feature":"extrude-2","name":"End holes"})"));
    api.good(commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
}

} // namespace

// R-SKT-037 TC-2: of a part made here, its holes, slots and patterns, and what the member named, in the order of the part.
TEST(named_features, a_part_made_here) {
    commands::Work work;
    work.good(commands::part("Bracket"));
    work.good(commands::extrude("part-1", 40, 20, 10));
    work.good(commands::make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[]})"));
    Model model = work.model();
    auto part = std::make_shared<Part>(*model.parts[0]);
    part->features.push_back(step("hole-1", "hole", "Hole 1", {{"positions", positions(4)}}));
    part->features.push_back(step("slot-1", "slot", "Slot 1"));
    part->features.push_back(step("fillet-1", "fillet", "Grip edge"));
    part->features.push_back(step("fillet-2", "fillet", "Fillet 2"));
    model.parts[0] = part;
    EXPECT_EQ(attach::automatic_name(*part->features[0]), "Extrude 1");
    EXPECT_EQ(labels(attach::named_features(model, *part, "sketch-1")), (std::vector<std::string>{"Hole 1 (4)", "Slot 1", "Grip edge"}));

    // Behind the rollback bar, or switched off, a feature is not offered.
    part->marker = 3;
    EXPECT_EQ(labels(attach::named_features(model, *part, "sketch-1")), (std::vector<std::string>{"Hole 1 (4)"}));
    part->marker.reset();
    auto off = *part->features[3];
    off.suppressed = true;
    part->features[3] = std::make_shared<const Feature>(off);
    EXPECT_EQ(labels(attach::named_features(model, *part, "sketch-1")), (std::vector<std::string>{"Hole 1 (4)", "Grip edge"}));
}

// R-SKT-037 TC-3, and C5: the four end holes come in as one step, and go again when unticked; the rest stays.
TEST(named_features, tick_and_untick) {
    Api api;
    beam(api);
    const auto listed = api.view("named_features", R"({"sketch":"sketch-3","body":"extrude-1"})");
    ASSERT_FALSE(listed.member("problem")) << json::write(listed);
    EXPECT_EQ(*listed.member("part")->as<std::string>(), "part-1");
    ASSERT_EQ(listed.member("features")->as<json::Array>()->size(), 1U);
    const auto &row = listed.member("features")->as<json::Array>()->at(0);
    EXPECT_EQ(*row.member("feature")->as<std::string>(), "extrude-2");
    EXPECT_EQ(*row.member("label")->as<std::string>(), "End holes (4)"); // one cut of four regions
    EXPECT_FALSE(*row.member("ticked")->as<bool>());

    // Other projected edges: the outline of the beam.
    api.good(commands::make("rename_feature", R"({"feature":"extrude-1","name":"Beam"})"));
    api.good(project_feature("sketch-3", "extrude-1", true));
    const auto outline = api.entities("sketch-3", "line").size();
    EXPECT_EQ(outline, 4U);

    api.good(project_feature("sketch-3", "extrude-2", true));
    const auto circles = api.entities("sketch-3", "circle");
    ASSERT_EQ(circles.size(), 4U); // the upper and the lower edge of a hole fall on one circle
    const std::vector<std::array<double, 2>> centres{{{5, 5}}, {{5, 15}}, {{75, 5}}, {{75, 15}}};
    for (const auto &[x, y] : centres) {
        int found = 0;
        for (const auto &one : circles) {
            const auto &c = *one.member("center")->as<json::Array>();
            if (std::abs(*c[0].as<double>() - x) < 1e-6 && std::abs(*c[1].as<double>() - y) < 1e-6 && std::abs(*one.member("radius")->as<double>() - 2.5) < 1e-6)
                ++found;
        }
        EXPECT_EQ(found, 1) << x << ", " << y;
    }
    const auto ticked = api.view("named_features", R"({"sketch":"sketch-3","part":"part-1"})");
    ASSERT_EQ(ticked.member("features")->as<json::Array>()->size(), 2U);
    for (const auto &one : *ticked.member("features")->as<json::Array>())
        EXPECT_TRUE(*one.member("ticked")->as<bool>()) << *one.member("label")->as<std::string>();
    EXPECT_EQ(api.run(project_feature("sketch-3", "extrude-2", true)), "End holes is in this sketch already");

    // One undo step takes them all back, and redo brings them again.
    ASSERT_EQ(hc_undo(api.context.get(), nullptr), HC_OK);
    EXPECT_EQ(api.entities("sketch-3", "circle").size(), 0U);
    EXPECT_EQ(api.entities("sketch-3", "line").size(), outline);
    ASSERT_EQ(hc_redo(api.context.get(), nullptr), HC_OK);
    EXPECT_EQ(api.entities("sketch-3", "circle").size(), 4U);

    api.good(project_feature("sketch-3", "extrude-2", false));
    EXPECT_EQ(api.entities("sketch-3", "circle").size(), 0U);
    EXPECT_EQ(api.entities("sketch-3", "line").size(), outline);
    EXPECT_EQ(api.run(project_feature("sketch-3", "extrude-2", false)), "Nothing of End holes is in this sketch");
    ASSERT_EQ(hc_undo(api.context.get(), nullptr), HC_OK);
    EXPECT_EQ(api.entities("sketch-3", "circle").size(), 4U);
}

// What is not offered is refused, and the views say what is wrong.
TEST(named_features, refusals_and_views) {
    Api api;
    beam(api);
    EXPECT_EQ(api.run(project_feature("sketch-3", "extrude-1", true)), "This feature has no name of its own to project it by");
    EXPECT_EQ(api.run(project_feature("sketch-3", "extrude-9", true)), "There is no feature extrude-9.");
    // The holes are cut with sketch-2: they cannot go into it.
    EXPECT_EQ(api.run(project_feature("sketch-2", "extrude-2", true)), "This feature is built from this sketch");
    EXPECT_TRUE(api.view("named_features", R"({"sketch":"sketch-3","part":"part-9"})").member("problem"));
    EXPECT_TRUE(api.view("named_features", R"({"sketch":"sketch-9","part":"part-1"})").member("problem"));

    // A box with no named features: an empty list, and the parts to choose from.
    api.good(commands::part("Box"));
    api.good(commands::extrude("part-2", 10, 10, 10));
    const auto box = api.view("named_features", R"({"sketch":"sketch-3","body":"extrude-3"})");
    EXPECT_EQ(*box.member("part")->as<std::string>(), "part-2");
    EXPECT_TRUE(box.member("features")->as<json::Array>()->empty());
    ASSERT_EQ(box.member("parts")->as<json::Array>()->size(), 2U);
    EXPECT_EQ(*box.member("parts")->as<json::Array>()->at(1).member("name")->as<std::string>(), "Box");

    // The edges of the holes, on the beam: four circles above and four below.
    const auto edges = api.view("feature_edges", R"({"feature":"extrude-2"})");
    ASSERT_EQ(edges.member("bodies")->as<json::Array>()->size(), 1U);
    const auto &on = edges.member("bodies")->as<json::Array>()->at(0);
    EXPECT_EQ(*on.member("body")->as<std::string>(), "extrude-1");
    EXPECT_EQ(on.member("edges")->as<json::Array>()->size(), 8U);
    EXPECT_TRUE(api.view("feature_edges", R"({"feature":"extrude-9"})").member("problem"));
}
