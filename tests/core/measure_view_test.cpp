// The view `measure` of hc_query() (R-VIEW-011 C1 to C3, C8, C10).
#include "hackcad/hc_api.h"

#include "core/json.h"
#include "core/schema.h"

#include <cmath>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "commands.h"
#include "temporary.h"

namespace {

using Context = std::unique_ptr<hc_context, decltype(&hc_destroy)>;

constexpr double PI = 3.14159265358979323846;

// A 40 x 20 x 10 mm block, extrude-1, with an 8 mm hole cut through it at (x, y) by extrude-2.
Context block_with_a_hole(double x, double y) {
    Context context(hc_create(), &hc_destroy);
    EXPECT_EQ(hc_new(context.get()), HC_OK) << hc_last_error();
    EXPECT_EQ(hc_execute(context.get(), commands::part("Box").c_str(), nullptr), HC_OK) << hc_last_error();
    EXPECT_EQ(hc_execute(context.get(), commands::extrude("part-1", 40, 20, 10).c_str(), nullptr), HC_OK) << hc_last_error();
    const std::string circle = R"({"part":"part-1","entities":[{"id":"circle-1","kind":"circle","center":[)" + std::to_string(x) + "," +
                               std::to_string(y) + R"(],"radius":4}],"constraints":[]})";
    EXPECT_EQ(hc_execute(context.get(), commands::make("add_sketch", circle).c_str(), nullptr), HC_OK) << hc_last_error();
    const char *sketch = nullptr;
    EXPECT_EQ(hc_query(context.get(), "sketch", R"({"sketch":"sketch-1"})", &sketch), HC_OK) << hc_last_error();
    const auto read = json::parse(sketch ? sketch : "{}").value();
    const auto *regions = read.member("regions");
    EXPECT_TRUE(regions && !regions->as<json::Array>()->empty()) << (sketch ? sketch : "");
    const auto region = regions ? *regions->as<json::Array>()->front().member("name")->as<std::string>() : std::string();
    EXPECT_EQ(hc_execute(context.get(),
                         commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":[")" + region +
                                                           R"("],"operation":"cut","distance":30,"direction":"symmetric"})")
                             .c_str(),
                         nullptr),
              HC_OK)
        << hc_last_error();
    EXPECT_EQ(hc_wait_rebuild(context.get(), 30000), HC_OK) << hc_last_error();
    return context;
}

// What `measure` gives, checked against the schema.
json::Value measure(const Context &context, const std::string &picks) {
    const char *text = nullptr;
    EXPECT_EQ(hc_query(context.get(), "measure", (R"({"picks":)" + picks + "}").c_str(), &text), HC_OK) << hc_last_error();
    const auto value = json::parse(text ? text : "").value_or(json::Value{});
    EXPECT_EQ(schema::check(value, *schema::definition("view:measure")).value_or(""), "") << (text ? text : "");
    return value;
}

double number(const json::Value &value, const char *name) {
    const auto *member = value.member(name);
    return member && member->as<double>() ? *member->as<double>() : NAN;
}

const json::Value &pick(const json::Value &measured, std::size_t n) { return (*measured.member("picks")->as<json::Array>())[n]; }

// The edge of the body whose length is that of the hole's rim.
std::optional<std::uint32_t> rim(const Context &context) {
    for (std::uint32_t edge = 1; edge < 100; ++edge) {
        double length = 0;
        if (hc_measure_edge(context.get(), "extrude-1", edge, &length) != HC_OK)
            break;
        if (std::abs(length - 8 * PI) < 1e-6)
            return edge;
    }
    return {};
}

std::string history_of(const Context &context) {
    const char *text = nullptr;
    EXPECT_EQ(hc_query(context.get(), "history", "{}", &text), HC_OK) << hc_last_error();
    return text ? text : "";
}

} // namespace

// R-VIEW-011 C2: one pick gives its size; a circle its radius and diameter.
TEST(measure_view, one_pick) {
    const auto context = block_with_a_hole(20, 10);
    const auto edge = rim(context);
    ASSERT_TRUE(edge);
    const auto measured = measure(context, R"([{"body":"extrude-1","kind":"edge","number":)" + std::to_string(*edge) + "}]");
    ASSERT_TRUE(measured.member("picks")) << json::write(measured);
    EXPECT_NEAR(number(pick(measured, 0), "diameter"), 8, 1e-9);
    EXPECT_NEAR(number(pick(measured, 0), "radius"), 4, 1e-9);
    EXPECT_EQ(*pick(measured, 0).member("form")->as<std::string>(), "circle");
    EXPECT_TRUE(pick(measured, 0).member("name")) << "a clicked edge is given back by name";
    EXPECT_FALSE(measured.member("between"));
}

// C1: two corners of the block, found by where they are; the difference along X, Y and Z.
TEST(measure_view, two_corners) {
    const auto context = block_with_a_hole(20, 10);
    const auto first = measure(context, R"([{"body":"extrude-1","kind":"edge","number":1}])");
    ASSERT_TRUE(first.member("picks")) << json::write(first);
    // The block's corners, from the extent of one of its faces' edges: ask for every corner of the box in turn.
    std::optional<json::Value> found;
    for (const double x : {-20.0, 0.0})
        for (const double y : {-10.0, 0.0}) {
            const std::string a = "[" + std::to_string(x) + "," + std::to_string(y) + ",0]";
            const std::string b = "[" + std::to_string(x + 40) + "," + std::to_string(y + 20) + ",10]";
            const auto measured =
                measure(context, R"([{"body":"extrude-1","kind":"corner","at":)" + a + R"(},{"body":"extrude-1","kind":"corner","at":)" + b + "}]");
            if (measured.member("between"))
                found = measured;
        }
    ASSERT_TRUE(found) << "no corner of the block at either place";
    const auto &between = *found->member("between");
    EXPECT_NEAR(number(between, "distance"), std::sqrt(40.0 * 40 + 20 * 20 + 10 * 10), 1e-4);
    const auto &along = *between.member("along")->as<json::Array>();
    EXPECT_NEAR(*along[0].as<double>(), 40, 1e-9);
    EXPECT_NEAR(*along[1].as<double>(), 20, 1e-9);
    EXPECT_NEAR(*along[2].as<double>(), 10, 1e-9);
    EXPECT_EQ(*between.member("contact")->as<std::string>(), "apart");
    EXPECT_TRUE(pick(*found, 0).member("name")) << "a corner is given back with an edge through it";

    // Asked again by its name and where it is, it is the same corner.
    json::Object again = *pick(*found, 0).as<json::Object>();
    const auto measured =
        measure(context, "[" + json::write(json::Value{json::Object{{"body", again.at("body")}, {"kind", again.at("kind")}, {"name", again.at("name")}, {"at", again.at("at")}}}) + "]");
    ASSERT_TRUE(measured.member("picks")) << json::write(measured);
    EXPECT_EQ(json::write(*pick(measured, 0).member("at")), json::write(again.at("at")));

    EXPECT_EQ(*measure(context, R"([{"body":"extrude-1","kind":"corner","at":[1000,0,0]}])").member("problem")->as<std::string>(),
              "There is no corner of extrude-1 there.");
}

// Wrong picks are refused with a reason, not a value.
TEST(measure_view, wrong_picks) {
    const auto context = block_with_a_hole(20, 10);
    EXPECT_EQ(*measure(context, "[]").member("problem")->as<std::string>(), "Measure takes one pick or two.");
    EXPECT_EQ(*measure(context, R"([{"body":"extrude-1","kind":"edge","number":999}])").member("problem")->as<std::string>(),
              "The body has no edge 999.");
    EXPECT_EQ(*measure(context, R"([{"body":"extrude-1","kind":"face"}])").member("problem")->as<std::string>(),
              "A picked face needs its `number` or its `name`.");
    const char *text = nullptr;
    EXPECT_EQ(hc_query(context.get(), "measure", R"({"picks":[{"body":"extrude-1","kind":"vertex","number":1}]})", &text), HC_BAD_ARGUMENT);
}

// TC-5 (as built: the hole's cut stands in for a fillet, which HackCAD does not have yet).
TEST(measure_view, asking_changes_nothing) {
    const Temporary folder;
    const auto path = folder.path("holed.hackcad");
    const auto context = block_with_a_hole(20, 10);
    ASSERT_EQ(hc_save(context.get(), path.c_str()), HC_OK) << hc_last_error();
    const auto history = history_of(context), saved = bytes_of(path);
    const auto edge = rim(context);
    ASSERT_TRUE(edge);
    const std::string clicked = R"({"body":"extrude-1","kind":"edge","number":)" + std::to_string(*edge) + "}";
    json::Value name;
    for (int i = 0; i < 100; ++i) {
        const auto measured = measure(context, "[" + clicked + R"(,{"body":"extrude-1","kind":"face","number":)" + std::to_string(1 + i % 6) + "}]");
        ASSERT_TRUE(measured.member("between")) << json::write(measured);
        name = *pick(measured, 0).member("name");
    }
    hc_save_state state;
    ASSERT_EQ(hc_get_save_state(context.get(), &state), HC_OK);
    EXPECT_FALSE(state.unsaved);
    EXPECT_EQ(history_of(context), history);
    ASSERT_EQ(hc_save(context.get(), path.c_str()), HC_OK) << hc_last_error();
    EXPECT_EQ(bytes_of(path), saved);

    const std::string by_name = R"([{"body":"extrude-1","kind":"edge","name":)" + json::write(name) + "}]";
    EXPECT_NEAR(number(pick(measure(context, by_name), 0), "diameter"), 8, 1e-9);
    ASSERT_EQ(hc_execute(context.get(), commands::make("delete_feature", R"({"feature":"extrude-2"})").c_str(), nullptr), HC_OK)
        << hc_last_error();
    ASSERT_EQ(hc_wait_rebuild(context.get(), 30000), HC_OK) << hc_last_error();
    const auto gone = measure(context, by_name);
    EXPECT_EQ(json::write(gone), R"({"gone":{"kind":"edge","pick":1},"problem":"The picked edge is gone."})");
}
