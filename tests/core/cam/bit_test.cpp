// The tool library (R-CAM-005): what a bit is, which ones cannot be right, and the layers of the library.
#include "../temporary.h"
#include "bit_work.h"
#include "core/cam/material.h"
#include "core/schema.h"
#include "hackcad/hc_api.h"
#include "hackcad/hc_library.h"

#include <algorithm>
#include <filesystem>
#include <memory>

using namespace cam_work;

namespace {

/** The library as the shell reads it. */
json::Value read_library(const json::Object &reading) {
    const std::unique_ptr<hc_bits, void (*)(hc_bits *)> loaded(hc_load_bits(json::write({reading}).c_str()), &hc_free_bits);
    EXPECT_NE(loaded, nullptr) << hc_last_error();
    auto all = *json::parse(hc_bits_text(loaded.get()));
    EXPECT_EQ(schema::check(all, *schema::definition("bit_library")).value_or(""), "");
    return all;
}

hc_status change(json::Object what) { return hc_change_bit_library(json::write({std::move(what)}).c_str()); }

/** The problem that a change of the quarter-inch bit makes. */
template <typename Change> std::string problem(Change &&change) {
    auto one = upcut("quarter", 0.25, 1, "B3");
    change(one);
    return cam::problem_of(one).value_or("");
}

} // namespace

// trace: R-CAM-005.TC-1, C1, C3, C4
TEST(bits, a_quarter_inch_bit_stays_a_quarter_inch_and_is_exactly_6_35_mm) {
    const Temporary member;
    auto one = upcut("", 0.25, 1, "B3");
    one.name = "1/4 in flat upcut";
    one.cutting["softwood"] = {.chip_load = 0.002};
    ASSERT_EQ(change({{"do", text("save")}, {"to", text("mine")}, {"folder", text(member.path(""))}, {"bit", cam::to_json(one)}}), HC_OK) << hc_last_error();

    const auto all = read_library({{"member", text(member.path(""))}});
    const auto &first = list(all, "bits").front();
    EXPECT_EQ(word(first, "name"), "1/4 in flat upcut");
    EXPECT_EQ(word(first, "size"), "1/4 in");
    EXPECT_EQ(word(first, "drawer"), "B3");
    EXPECT_EQ(word(first, "flute"), "upcut");
    EXPECT_EQ(*first.member("flutes")->as<double>(), 2);
    EXPECT_EQ(*first.member("width")->as<double>(), 6.35); // to the last bit
    EXPECT_TRUE(*first.member("owned")->as<bool>());
    const auto again = cam::bit_of(first);
    EXPECT_EQ(again.unit, "in");
    EXPECT_EQ(again.diameter, 0.25);
    EXPECT_EQ(again.cutting.at("softwood").chip_load, 0.002);
}

// trace: R-CAM-005.TC-2, C2
TEST(bits, one_that_cannot_be_right_is_refused_with_its_field) {
    EXPECT_EQ(problem([](auto &) {}), "");
    EXPECT_NE(problem([](auto &one) { one.diameter = 0; }).find("diameter"), std::string::npos);
    EXPECT_NE(problem([](auto &one) { one.cutting_length = 0; }).find("cutting length"), std::string::npos);
    EXPECT_NE(problem([](auto &one) { one.flutes = 0; }).find("flutes"), std::string::npos);
    EXPECT_EQ(problem([](auto &one) { one.unit = "mm", one.cutting_length = 30, one.reach = 25; }), "The cutting length cannot be longer than the reach.");
    auto steep = pointed("v175", "v_bit", 0.5, 175);
    EXPECT_NE(cam::problem_of(steep).value_or("").find("angle"), std::string::npos);
    steep.angle = 170;
    EXPECT_EQ(cam::problem_of(steep).value_or(""), "");

    const Temporary member;
    steep.angle = 175;
    EXPECT_EQ(change({{"do", text("save")}, {"to", text("mine")}, {"folder", text(member.path(""))}, {"bit", cam::to_json(steep)}}), HC_BAD_COMMAND);
    EXPECT_FALSE(std::filesystem::exists(member.path("bits")));
}

// trace: R-CAM-005.TC-5, C5, C7, C8, C9
TEST(bits, the_starter_set_is_never_called_owned_until_somebody_adds_a_bit) {
    const auto alone = read_library({});
    const auto count = list(alone, "bits").size();
    EXPECT_EQ(count, cam::starter_bits().bits.size());
    for (const auto &one : list(alone, "bits"))
        EXPECT_FALSE(*one.member("owned")->as<bool>()) << word(one, "name");

    const Temporary member;
    auto mine = *cam::find(cam::starter_bits().bits, "whiteside-ru2100");
    mine.drawer = "B3";
    ASSERT_EQ(change({{"do", text("save")}, {"to", text("mine")}, {"folder", text(member.path(""))}, {"bit", cam::to_json(mine)}}), HC_OK) << hc_last_error();
    const auto with = read_library({{"member", text(member.path(""))}});
    ASSERT_EQ(list(with, "bits").size(), count); // it takes the place of the built-in one
    EXPECT_EQ(word(list(with, "bits").front(), "id"), "whiteside-ru2100");
    EXPECT_TRUE(list(with, "bits").front().member("sources")); // and still says where its numbers come from

    ASSERT_EQ(change({{"do", text("remove")}, {"to", text("mine")}, {"folder", text(member.path(""))}, {"id", text("whiteside-ru2100")}}), HC_OK);
    EXPECT_FALSE(*list(read_library({{"member", text(member.path(""))}}), "bits").front().member("owned")->as<bool>());
}

// trace: R-CAM-005.TC-4, C1, C8, C10
TEST(bits, every_built_in_bit_can_be_right_and_names_its_sources) {
    for (const auto &one : cam::starter_bits().bits) {
        EXPECT_EQ(cam::problem_of(one).value_or(""), "") << one.id;
        const auto *sources = one.unknown.contains("sources") ? one.unknown.at("sources").as<json::Object>() : nullptr;
        ASSERT_TRUE(sources && sources->contains("size") && sources->contains("numbers")) << one.id;
        for (const auto &[what, source] : *sources)
            EXPECT_TRUE(word(source, "link").starts_with("https://") && !word(source, "date").empty()) << one.id << " " << what;
        for (const auto &[material, cutting] : one.cutting) {
            EXPECT_TRUE(cutting.chip_load) << one.id << " " << material;
            EXPECT_LE(cutting.depth_per_pass.value_or(0), one.diameter) << one.id << " " << material; // never deeper than wide
        }
    }
}

// trace: R-CAM-005.C1
TEST(bits, a_faulty_file_is_named_and_the_rest_still_shows) {
    const Temporary member;
    std::filesystem::create_directory(member.folder() / "bits");
    put(member.path("bits/bad.json"), R"({"id":"bad","name":"Bad","type":"flat","unit":"in","diameter":0,"cuttingLength":1,"reach":1,"shank":1,"flutes":2})");
    const auto all = read_library({{"member", text(member.path(""))}});
    ASSERT_EQ(list(all, "problems").size(), 1U);
    EXPECT_EQ(word(list(all, "problems").front(), "file"), "bad.json");
    EXPECT_EQ(list(all, "bits").size(), cam::starter_bits().bits.size());
}

// trace: R-CAM-007.C1
TEST(bits, the_name_of_a_stock_says_what_it_cuts_like) {
    for (const auto &[name, id] : std::vector<std::pair<std::string, std::string>>{{"Birch plywood", "plywood"}, {"Cherry", "hardwood"}, {"Oak", "hardwood"}, {"Maple", "hardwood"}, {"Walnut", "hardwood"},
             {"MDF", "mdf"}, {"Softwood", "softwood"}, {"Aluminium 6061-T6", "aluminium"}, {"Brass 360", "brass"}, {"Stainless 304", "steel"}, {"Hardboard", ""}, {"Cheese", ""}})
        EXPECT_EQ(cam::material_named(name), id) << name;
}
