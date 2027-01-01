// The templates of the start screen and the built-in samples (R-APP-015 C4, C5, R-LIB-011 C4): each builds in millimetres and in
// inches, takes its sizes from settings in the project's units, and an unknown one is refused.
#include "core/bodies.h"
#include "core/kernel/kernel.h"
#include "core/profiles.h"
#include "core/starters.h"

#include <gtest/gtest.h>

#include <string>
#include <variant>
#include <vector>

namespace {

core::Model built(const std::string &id, core::Units units) {
    const auto *starter = core::find_starter(id);
    EXPECT_NE(starter, nullptr) << id;
    core::Model model;
    model.units = units;
    auto made = starter ? core::build_starter(*starter, model) : std::variant<core::Model, core::Refusal>(core::Refusal{"none"});
    if (const auto *refusal = std::get_if<core::Refusal>(&made)) {
        ADD_FAILURE() << id << ": " << refusal->reason;
        return {};
    }
    return std::get<core::Model>(made);
}

kernel::Measures measured(const core::Model &model, const std::string &body) {
    const auto shape = core::shape(model, body);
    EXPECT_TRUE(shape && *shape) << body;
    if (!shape || !*shape)
        return {};
    const auto measures = kernel::measure(**shape);
    EXPECT_TRUE(measures);
    return measures ? *measures : kernel::Measures{};
}

} // namespace

// Every starter builds in both units, and every body it makes has a volume.
TEST(starters, every_one_builds_in_millimetres_and_inches) {
    ASSERT_GE(core::starters().size(), 9u);
    for (const auto &starter : core::starters())
        for (const auto units : {core::Units::mm, core::Units::inch_fractions}) {
            const auto model = built(starter.id, units);
            ASSERT_EQ(model.parts.size(), starter.id == "sample-handheld" ? 5u : 1u) << starter.id;
            EXPECT_FALSE(model.parameters.empty()) << starter.id;
            EXPECT_GT(measured(model, "extrude-1").volume, 0) << starter.id;
        }
}

// The templates that the project types name are all there, and samples are of each type, with a description and an owner.
TEST(starters, the_types_name_templates_that_exist) {
    const auto profiles = core::load_profiles("");
    for (const auto &type : profiles.types)
        for (const auto &named : type.templates)
            EXPECT_NE(core::find_starter(named.id), nullptr) << type.id << " names " << named.id;
    for (const auto *id : {"box", "enclosure", "bracket"})
        EXPECT_NE(core::find_starter(id), nullptr) << id;
    std::vector<std::string> types;
    for (const auto &starter : core::starters())
        if (!starter.type.empty()) {
            EXPECT_FALSE(starter.description.empty()) << starter.id;
            EXPECT_EQ(starter.owner, "HackCAD");
            types.push_back(starter.type);
        }
    EXPECT_EQ(types.size(), 5u); // two are electronics
    EXPECT_EQ(core::find_starter("no-such-template"), nullptr);
}

// The sizes follow the project's units: a box in inches is 5 in wide, one in millimetres 120 mm, and both are hollow.
TEST(starters, sizes_follow_the_units) {
    const auto mm = measured(built("box", core::Units::mm), "extrude-1");
    EXPECT_NEAR(mm.high.x - mm.low.x, 120, 1e-6);
    EXPECT_LT(mm.volume, 120.0 * 80 * 60 / 2);
    const auto in = measured(built("box", core::Units::inch_fractions), "extrude-1");
    EXPECT_NEAR(in.high.x - in.low.x, 5 * 25.4, 1e-6);
    const auto enclosure = built("enclosure", core::Units::mm);
    EXPECT_GT(measured(enclosure, "extrude-2").low.z, 35);
    EXPECT_NEAR(measured(built("bracket", core::Units::mm), "extrude-1").high.z, 60, 1e-6);
    const auto shelf = measured(built("bookshelf", core::Units::mm), "extrude-1");
    EXPECT_GT(shelf.volume, 2 * 800.0 * 250 * 18);
    const auto plate = built("sample-mounting-plate", core::Units::mm);
    EXPECT_LT(measured(plate, "extrude-1").volume, 120.0 * 80 * 6 - 3);
}
