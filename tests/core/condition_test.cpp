// Conditions on features (R-PRM-012): a yes/no parameter switches a feature on and off, through the commands that a member's
// clicks become.
#include "core/json.h"
#include "core/model.h"
#include "core/params/names.h"
#include "core/params/parameters.h"

#include <algorithm>
#include <numbers>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "pattern_work.h"

namespace {

using pattern_work::Work;

const std::string TOP = "extrude-1/region(line-1,line-2,line-3,line-4)/end";

// A 2 x 1 bin of 83.5 x 41.5 x 7 with a flat magnet hole of 6 x 2 under each of its eight corners of cells: one cut, called
// Magnet holes, repeated four by two by a pattern.
struct Bin : Work {
    Bin() {
        good(commands::extrude("part-1", 83.5, 41.5, 7));
        ++extrudes;
        EXPECT_EQ(parameter("magnets", "yes"), "ok");
        EXPECT_EQ(parameter("wall", "2 mm"), "ok");
        good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":7},"entities":[)"
                                          R"({"id":"circle-1","kind":"circle","center":[10,10],"radius":3}],"constraints":[]})"));
        good(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["circle-1"],"distance":2,)"
                                           R"("operation":"cut","body":"extrude-1","reverse":true})"));
        EXPECT_EQ(command("rename_feature", R"({"feature":"extrude-2","name":"Magnet holes"})"), "ok");
        EXPECT_EQ(command("add_pattern", R"({"part":"part-1","items":"steps","steps":["extrude-2"],"kind":"linear",)"
                                         R"("direction1":[1,0,0],"count1":4,"spacing1":21,"direction2":[0,1,0],"count2":2,"spacing2":21})"),
                  "ok");
    }
    std::string id(const std::string &name) const {
        const auto *found = core::params::named(model(), name);
        EXPECT_NE(found, nullptr) << name;
        return found ? found->id : std::string();
    }
    // Gives the feature the condition `parameter = value`; an empty parameter takes it away (Always).
    std::string condition(const std::string &feature, const std::string &parameter, bool value = true) {
        return command("set_condition", R"({"feature":")" + feature + "\"" +
                                            (parameter.empty() ? std::string()
                                                               : R"(,"parameter":")" + parameter + R"(","value":)" + (value ? "true" : "false")) +
                                            "}");
    }
    double volume() const { return measures("extrude-1").volume; }
    // The names of all faces of the bin, sorted.
    std::vector<std::string> names() const {
        const auto made = body("extrude-1");
        std::vector<std::string> all;
        if (made.solid)
            for (const auto &face : made.solid->faces)
                all.insert(all.end(), face.begin(), face.end());
        std::sort(all.begin(), all.end());
        return all;
    }
    // A copy of a feature; an empty one when there is none.
    core::Feature feature(const std::string &feature_id) const {
        for (const auto &part : model().parts)
            for (const auto &one : part->features)
                if (one->id == feature_id)
                    return *one;
        ADD_FAILURE() << "no feature " << feature_id;
        return {};
    }
};

constexpr double PLAIN = 83.5 * 41.5 * 7;
constexpr double HOLE = std::numbers::pi * 9 * 2; // one magnet hole of 6 x 2

} // namespace

// R-PRM-012 TC-1: the magnet holes switched off and on again.
TEST(condition, eight_magnet_holes) {
    Bin bin;
    ASSERT_EQ(bin.condition("extrude-2", bin.id("magnets")), "ok");
    const auto holes = bin.feature("extrude-2");
    ASSERT_TRUE(holes.condition);
    EXPECT_EQ(holes.condition->parameter, bin.id("magnets"));
    EXPECT_TRUE(holes.condition->value);
    const double with = bin.volume();
    const auto named = bin.names();
    EXPECT_NEAR(PLAIN - with, 8 * HOLE, 0.1) << "eight holes";

    ASSERT_EQ(bin.set_parameter(bin.id("magnets"), "no"), "ok");
    EXPECT_NEAR(bin.volume() - with, 8 * HOLE, 0.1) << "452.39 mm3 more without the holes";
    EXPECT_TRUE(bin.body("extrude-1").up_to_date);
    EXPECT_EQ(bin.step("extrude-1", "extrude-2").state, eval::State::suppressed);
    EXPECT_EQ(bin.step("extrude-1", "extrude-2").off, "magnets = yes");
    EXPECT_EQ(bin.step("extrude-1", "pattern-1").state, eval::State::not_built);
    EXPECT_EQ(bin.step("extrude-1", "pattern-1").because, "Magnet holes");
    EXPECT_TRUE(bin.feature("extrude-2").condition) << "it keeps its condition and its settings while it is off";

    ASSERT_EQ(bin.set_parameter(bin.id("magnets"), "yes"), "ok");
    EXPECT_NEAR(bin.volume(), with, 1e-6);
    EXPECT_EQ(bin.names(), named) << "the faces of the holes have the names they had";

    // Kept in the file.
    const auto text = json::write(core::to_json(bin.model()));
    EXPECT_NE(text.find(R"("condition":{"parameter":")" + bin.id("magnets") + R"(","value":true})"), std::string::npos) << text;
    const auto read = core::read(core::write(bin.model()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    const auto &again = *std::get<core::Model>(read).parts.front()->features[2];
    ASSERT_TRUE(again.condition);
    EXPECT_EQ(*again.condition, *holes.condition);
}

// R-PRM-012 TC-2: a chamfer on the rim of a magnet hole is not built while the holes are off, and that is no error.
TEST(condition, a_feature_that_depends_on_it) {
    Bin bin;
    ASSERT_EQ(bin.condition("extrude-2", bin.id("magnets")), "ok");
    std::string bore;
    for (const auto &name : bin.names())
        if (name.starts_with("extrude-2/") && name.find("/side") != std::string::npos)
            bore = name;
    ASSERT_FALSE(bore.empty());
    const auto edge = std::min(bore, TOP) + "+" + std::max(bore, TOP);
    ASSERT_EQ(bin.command("add_chamfer", R"({"part":"part-1","groups":[{"letter":"A","edges":[{"feature":"extrude-1","path":")" + edge +
                                             R"("}]}],"sizeA":0.5})"),
              "ok");
    ASSERT_EQ(bin.step("extrude-1", "chamfer-1").state, eval::State::built);

    ASSERT_EQ(bin.set_parameter(bin.id("magnets"), "no"), "ok");
    const auto chamfer = bin.step("extrude-1", "chamfer-1");
    EXPECT_EQ(chamfer.state, eval::State::not_built);
    EXPECT_EQ(chamfer.because, "Magnet holes");
    EXPECT_FALSE(chamfer.failure);
    const auto made = bin.body("extrude-1");
    EXPECT_TRUE(made.up_to_date) << "no errors: " << made.failed;
    EXPECT_NEAR(bin.volume(), PLAIN, 1e-6);

    ASSERT_EQ(bin.set_parameter(bin.id("magnets"), "yes"), "ok");
    EXPECT_EQ(bin.step("extrude-1", "chamfer-1").state, eval::State::built) << "it comes back by itself";
}

// R-PRM-012 TC-3: suppressed by hand, the holes stay off whatever the condition says.
TEST(condition, suppressed_by_hand) {
    Bin bin;
    ASSERT_EQ(bin.condition("extrude-2", bin.id("magnets")), "ok");
    ASSERT_EQ(bin.command("suppress_steps", R"({"features":["extrude-2","pattern-1"],"suppressed":true})"), "ok");
    for (const auto *value : {"yes", "no", "yes"}) {
        ASSERT_EQ(bin.set_parameter(bin.id("magnets"), value), "ok");
        EXPECT_NEAR(bin.volume(), PLAIN, 1e-6) << value;
        const auto step = bin.step("extrude-1", "extrude-2");
        EXPECT_EQ(step.state, eval::State::suppressed) << value;
        EXPECT_EQ(step.off, "") << "suppressed by hand, not by its condition";
    }
}

// R-PRM-012 TC-4: only a yes/no parameter can be a condition; deleted and replaced by its value, it leaves the feature as it was.
TEST(condition, what_can_be_a_condition) {
    Bin bin;
    ASSERT_EQ(bin.set_parameter(bin.id("magnets"), "no"), "ok");
    EXPECT_EQ(bin.condition("extrude-2", bin.id("wall")), "A condition needs a yes/no parameter");
    EXPECT_FALSE(bin.feature("extrude-2").condition);
    EXPECT_EQ(bin.condition("extrude-2", "parameter-99"), "`args.parameter` names no parameter in this document: parameter-99");

    ASSERT_EQ(bin.condition("extrude-2", bin.id("magnets")), "ok");
    const auto magnets = bin.id("magnets");
    const auto uses = core::params::uses(bin.model(), magnets);
    ASSERT_EQ(uses.size(), 1u) << "the condition is a use of magnets (C7)";
    EXPECT_EQ(uses[0].id, "extrude-2");
    EXPECT_EQ(uses[0].field, "condition");
    EXPECT_EQ(bin.command("delete_parameter", R"({"parameter":")" + magnets + "\"}"), "magnets is used in 1 place");

    ASSERT_EQ(bin.command("delete_parameter", R"({"parameter":")" + magnets + R"(","replacement":{"value":"now"}})"), "ok");
    const auto holes = bin.feature("extrude-2");
    EXPECT_FALSE(holes.condition);
    EXPECT_TRUE(holes.suppressed) << "magnets was no, so the holes were off";
    EXPECT_EQ(bin.step("extrude-1", "extrude-2").state, eval::State::suppressed);
}

// Replaced by its value while it was met, the feature stays on; replaced by another yes/no parameter, that is the condition.
TEST(condition, replaced_when_met_or_by_another) {
    {
        Bin bin;
        ASSERT_EQ(bin.condition("extrude-2", bin.id("magnets")), "ok");
        ASSERT_EQ(bin.command("delete_parameter", R"({"parameter":")" + bin.id("magnets") + R"(","replacement":{"value":"now"}})"), "ok");
        EXPECT_FALSE(bin.feature("extrude-2").condition);
        EXPECT_FALSE(bin.feature("extrude-2").suppressed);
    }
    {
        Bin bin;
        ASSERT_EQ(bin.parameter("lid", "no"), "ok");
        const auto lid = bin.id("lid");
        ASSERT_EQ(bin.condition("extrude-2", bin.id("magnets"), false), "ok");
        EXPECT_EQ(bin.step("extrude-1", "extrude-2").off, "magnets = no");
        ASSERT_EQ(bin.command("delete_parameter", R"({"parameter":")" + bin.id("magnets") + R"(","replacement":{"parameter":")" + lid +
                                                      "\"}}"),
                  "ok");
        const auto holes = bin.feature("extrude-2");
        ASSERT_TRUE(holes.condition);
        EXPECT_EQ(holes.condition->parameter, lid);
        EXPECT_FALSE(holes.condition->value);
        EXPECT_EQ(bin.step("extrude-1", "extrude-2").state, eval::State::built) << "lid = no is met";
        ASSERT_EQ(bin.condition("extrude-2", ""), "ok");
        EXPECT_FALSE(bin.feature("extrude-2").condition) << "Always";
    }
}
