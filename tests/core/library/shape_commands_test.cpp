// The shape of a library part in an open sketch (R-LIB-019 TC-1 to TC-3 without the screen): added as lines of the sketch, or shown
// as a reference, by the commands that the window gives, and the view that its pictures and ghost come from.
#include "core/attach/attachment.h"
#include "core/files.h"
#include "core/json.h"
#include "core/library/insert_commands.h"
#include "core/library/parts_list.h"
#include "core/library/part.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/sketch/commands.h"
#include "core/sketch/overlay.h"
#include "core/sketch/polygons.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "../commands.h"
#include "../params_fixtures.h"
#include "library_work.h"

namespace {

using library_work::at;
using library_work::builtin;
using library_work::changed;
using params_fixtures::refusal;
using sketch::Kind;

const std::string OPEN = R"("feature":"sketch-1")";

// A plate with an open sketch, and shapes of library parts for it.
struct Desk {
    core::Session session;

    Desk() {
        params_fixtures::run(session, commands::part("Plate"));
        params_fixtures::run(session, commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top"},"entities":[],"constraints":[]})"));
    }
    std::string give(const std::string &type, const std::string &args) { return refusal(session, commands::make(type, "{" + args + "}")); }
    std::string bring(const std::string &command, const std::string &part, const std::string &size, const std::string &more) {
        return bring_file(command, builtin(part).text, size, more);
    }
    std::string bring_file(const std::string &command, const std::string &file, const std::string &size, const std::string &more) {
        return give(command, OPEN + R"(,"file":)" + json::write(json::Value{file}) + R"(,"size":")" + size + "\"," + more);
    }
    sketch::Sketch sketch() const { return std::get<sketch::Sketch>(core::sketch_commands::read(*session.document().snapshot(), "sketch-1")); }
    json::Value view(const std::string &part, const std::string &size, const std::string &more = "") const {
        const auto args = json::parse("{" + OPEN + R"(,"file":)" + json::write(json::Value{builtin(part).text}) + R"(,"size":")" + size + "\"" + more + "}");
        EXPECT_EQ(schema::check(*args, *schema::definition("query:part_shapes")).value_or(""), "");
        auto seen = core::views().at("part_shapes").read(session, *args);
        EXPECT_EQ(schema::check(seen, *schema::definition("view:part_shapes")).value_or(""), "");
        return seen;
    }
    std::size_t steps() const { return session.document().snapshot()->parts.front()->features.size(); }
};

std::vector<const sketch::Entity *> of_kind(const sketch::Sketch &sketch, Kind kind, bool shown) {
    std::vector<const sketch::Entity *> found;
    for (const auto &one : sketch.entities)
        if (one.kind == kind && one.overlay.has_value() == shown && !(shown ? one.overlay->construction : one.construction))
            found.push_back(&one);
    return found;
}

// Low x, low y, high x and high y of lines.
std::array<double, 4> box_of(const std::vector<const sketch::Entity *> &lines) {
    std::array<double, 4> box{1e9, 1e9, -1e9, -1e9};
    for (const auto *line : lines)
        for (std::size_t i = 0; i < 4; ++i) {
            box[i % 2] = std::min(box[i % 2], line->numbers[i]);
            box[2 + i % 2] = std::max(box[2 + i % 2], line->numbers[i]);
        }
    return box;
}

void expect_box(const std::array<double, 4> &box, const std::array<double, 4> &wanted) {
    for (std::size_t i = 0; i < 4; ++i)
        EXPECT_NEAR(box[i], wanted[i], 1e-3) << i;
}

const json::Value &side(const json::Value &view, const char *name) { return *view.member("sides")->member(name); }

} // namespace

// R-LIB-019 TC-1 (C4, C7, C8), F-SKT-13 AC1, AC3, AC6, AC7
TEST(shape_commands, a_nut_is_added_as_lines_of_the_sketch) {
    Desk desk;
    ASSERT_EQ(desk.bring("add_part_shape", "hex-nut-metric", "M3", R"("side":"top","position":[10,5])"), "");
    const auto s = desk.sketch();
    const auto lines = of_kind(s, Kind::line, false);
    ASSERT_EQ(lines.size(), 6U);
    expect_box(box_of(lines), {10 - 6.351 / 2, 5 - 2.75, 10 + 6.351 / 2, 5 + 2.75});
    ASSERT_EQ(s.polygons.size(), 1U) << "still a polygon, with its number of sides";
    EXPECT_TRUE(sketch::polygon_of(s, {lines.front()->id})->kept);
    const auto analysis = sketch::analyse(s);
    EXPECT_EQ(analysis.freedoms, 3) << "only its place and its angle are free";
    EXPECT_TRUE(analysis.redundant.empty() && analysis.conflicting.empty());
    EXPECT_TRUE(sketch::unmet(s).empty());
    const auto regions = sketch::regions(s);
    ASSERT_EQ(regions.list.size(), 1U) << "a closed shape that can be cut";
    EXPECT_NEAR(regions.list.front().area, std::sqrt(3) / 2 * 5.5 * 5.5, 0.01);
    EXPECT_TRUE(s.overlays.empty());

    const auto model = desk.session.document().snapshot();
    EXPECT_EQ(model->parts.size(), 1U);
    EXPECT_EQ(desk.steps(), 1U);
    EXPECT_TRUE(model->library.empty()) << "a copy points back to nothing";
    EXPECT_TRUE(core::library_commands::parts_list(*model).member("rows")->as<json::Array>()->empty());
    ASSERT_TRUE(desk.session.undo());
    EXPECT_TRUE(desk.sketch().entities.empty()) << "one step of undo";
}

// F-SKT-13 AC2: from the side it is as high as the nut, and a second shape beside it does not disturb the first.
TEST(shape_commands, two_shapes_keep_apart) {
    Desk desk;
    ASSERT_EQ(desk.bring("add_part_shape", "hex-nut-metric", "M3", R"("side":"top","position":[10,5])"), "");
    ASSERT_EQ(desk.bring("add_part_shape", "hex-nut-metric", "M3", R"("side":"side","position":[30,5])"), "");
    ASSERT_EQ(desk.bring("add_part_shape", "hex-nut-metric", "M4", R"("side":"top","position":[50,5])"), "");
    const auto s = desk.sketch();
    ASSERT_EQ(sketch::problem(s), std::nullopt);
    auto lines = of_kind(s, Kind::line, false);
    ASSERT_EQ(lines.size(), 16U);
    expect_box(box_of({lines.begin() + 6, lines.begin() + 10}), {30 - 2.75, 5 - 1.2, 30 + 2.75, 5 + 1.2});
    EXPECT_EQ(s.polygons.size(), 2U);
    EXPECT_EQ(sketch::analyse(s).freedoms, 9);
    EXPECT_EQ(sketch::regions(s).list.size(), 3U);
}

// R-LIB-019 TC-3 (C3)
TEST(shape_commands, a_rail_is_mirrored_and_turned_about_the_point_it_is_held_by) {
    Desk desk;
    const auto &rail = builtin("v-slot-2020");
    const auto size = rail.sizes.front().name;
    ASSERT_EQ(desk.bring("add_part_shape", rail.id, size, R"("side":"top","position":[20,0],"rotation":1,"mirrored":true)"), "");
    const auto s = desk.sketch();
    EXPECT_TRUE(sketch::unmet(s).empty());
    EXPECT_EQ(sketch::problem(s), std::nullopt);
    Desk straight;
    ASSERT_EQ(straight.bring("add_part_shape", rail.id, size, R"("side":"top")"), "");
    const auto plain = straight.sketch();
    ASSERT_EQ(plain.entities.size(), s.entities.size());
    for (std::size_t i = 0; i < s.entities.size(); ++i)
        if (s.entities[i].kind == Kind::line) { // (x, y) mirrored is (-x, y), then turned (-y, -x)
            EXPECT_NEAR(s.entities[i].numbers[0], 20 - plain.entities[i].numbers[1], 1e-6);
            EXPECT_NEAR(s.entities[i].numbers[1], -plain.entities[i].numbers[0], 1e-6);
        }
}

// R-LIB-019 TC-2 (C5, C6, C7), F-SKT-13 AC4, AC5
TEST(shape_commands, a_motor_is_shown_as_a_reference_that_needs_no_library) {
    Desk desk;
    const auto &motor = builtin("stepper-motor-nema-17");
    const auto size = motor.sizes.front().name;
    ASSERT_EQ(desk.bring("show_part_shape", motor.id, size, R"("side":"top","inner":true,"position":[4,3])"), "");
    auto s = desk.sketch();
    ASSERT_EQ(s.overlays.size(), 1U);
    EXPECT_EQ(s.overlays.front().name, motor.name + " " + size + ", top");
    const auto circles = of_kind(s, Kind::circle, true);
    EXPECT_GE(circles.size(), 5U) << "the boss and four holes";
    EXPECT_GE(std::count_if(circles.begin(), circles.end(), [](const auto *one) {
                  return std::abs(std::abs(one->numbers[0] - 4) - 15.5) < 1e-3 && std::abs(std::abs(one->numbers[1] - 3) - 15.5) < 1e-3;
              }), 4);
    EXPECT_TRUE(sketch::regions(s).list.empty());
    EXPECT_EQ(sketch::analyse(s).freedoms, 0) << "a reference is fixed";
    const auto model = desk.session.document().snapshot();
    EXPECT_EQ(model->library.count(motor.id), 1U) << "the project keeps the part's file";
    EXPECT_EQ(desk.steps(), 1U);
    EXPECT_EQ(model->parts.size(), 1U);
    EXPECT_TRUE(core::library_commands::parts_list(*model).member("rows")->as<json::Array>()->empty());

    // It says what it is of, in the file and in the view.
    const auto seen = core::views().at("sketch").read(desk.session, *json::parse(R"({"sketch":"sketch-1"})"));
    EXPECT_EQ(schema::check(seen, *schema::definition("view:sketch")).value_or(""), "");
    const auto &listed = seen.member("overlays")->as<json::Array>()->front();
    const auto *of = listed.member("part");
    ASSERT_NE(of, nullptr);
    EXPECT_EQ(*of->member("part")->as<std::string>(), motor.id);
    EXPECT_EQ(*of->member("version")->as<std::string>(), motor.version);
    EXPECT_EQ(*of->member("size")->as<std::string>(), size);
    EXPECT_EQ(*of->member("side")->as<std::string>(), "top");
    EXPECT_TRUE(*of->member("inner")->as<bool>());
    EXPECT_FALSE(*listed.member("lost")->as<bool>());

    // Written, read and changed elsewhere, it stays, as nothing of it is looked up in the library.
    const auto again = sketch::from_json(core::attach::feature_of(*model, "sketch-1")->params);
    ASSERT_TRUE(std::holds_alternative<sketch::Sketch>(again));
    ASSERT_EQ(desk.give("rename_part", R"("part":"part-1","name":"Holder")"), "");
    ASSERT_EQ(desk.give("draw_shape", OPEN + R"(,"shape":"line","points":[[1,1],[2,7]])"), "");
    s = desk.sketch();
    EXPECT_FALSE(s.overlays.front().lost);
    EXPECT_EQ(of_kind(s, Kind::circle, true).size(), circles.size());

    // Turned and moved, its middle goes where the shift says; back again it is where it was.
    ASSERT_EQ(desk.give("place_overlay", OPEN + R"(,"overlay":"overlay-1","shift":[50,0],"rotation":1,"mirrored":true)"), "");
    s = desk.sketch();
    EXPECT_GE(std::count_if(s.entities.begin(), s.entities.end(), [](const auto &one) {
                  return one.kind == Kind::circle && std::abs(std::abs(one.numbers[0] - 50) - 15.5) < 1e-3 && std::abs(std::abs(one.numbers[1]) - 15.5) < 1e-3;
              }), 4);
    ASSERT_EQ(desk.give("place_overlay", OPEN + R"(,"overlay":"overlay-1","shift":[4,3],"rotation":0,"mirrored":false)"), "");
    const auto back = desk.sketch();
    const auto now = of_kind(back, Kind::circle, true);
    ASSERT_EQ(now.size(), circles.size());

    // Copied into the sketch, its lines are ordinary ones.
    ASSERT_EQ(desk.give("copy_overlay", OPEN + R"(,"overlay":"overlay-1")"), "");
    s = desk.sketch();
    EXPECT_TRUE(s.overlays.empty());
    EXPECT_FALSE(sketch::regions(s).list.empty());
}

// R-LIB-019 C5: one step of undo; the same part may be shown twice.
TEST(shape_commands, a_reference_is_one_step) {
    Desk desk;
    for (const auto *more : {R"("side":"top")", R"("side":"side","position":[20,0])"})
        ASSERT_EQ(desk.bring("show_part_shape", "hex-nut-metric", "M3", more), "");
    ASSERT_EQ(desk.sketch().overlays.size(), 2U);
    EXPECT_EQ(desk.sketch().overlays.back().name, "Hex nut (metric) M3, side");
    ASSERT_TRUE(desk.session.undo());
    ASSERT_TRUE(desk.session.undo());
    EXPECT_TRUE(desk.sketch().overlays.empty());
    EXPECT_TRUE(desk.session.document().snapshot()->library.empty());
}

// R-LIB-019 C6: the settings that differ from the size are kept as what they come to, and a newer part changes no reference.
TEST(shape_commands, settings_and_versions_are_kept_with_a_reference) {
    Desk desk;
    params_fixtures::run(desk.session, params_fixtures::add("wide", "30 mm"));
    ASSERT_EQ(desk.bring("show_part_shape", "disc-magnet", builtin("disc-magnet").sizes.front().name, R"("side":"top","settings":{"outside":"wide"})"), "");
    auto s = desk.sketch();
    ASSERT_EQ(of_kind(s, Kind::circle, true).size(), 1U);
    EXPECT_NEAR(of_kind(s, Kind::circle, true).front()->numbers[2], 15, 1e-6);
    ASSERT_TRUE(s.overlays.front().part);
    EXPECT_EQ(s.overlays.front().part->settings.at("outside"), "30 mm");
    const auto version = s.overlays.front().part->version;
    const auto newer = changed(builtin("disc-magnet"), [](json::Value &file) { at(file, "version") = json::Value{std::string("9.0.0")}; });
    ASSERT_EQ(desk.give("update_part", R"("file":)" + json::write(json::Value{newer})), "");
    s = desk.sketch();
    EXPECT_EQ(s.overlays.front().part->version, version);
    EXPECT_NEAR(of_kind(s, Kind::circle, true).front()->numbers[2], 15, 1e-6);
}

// R-LIB-019 C1, C10: the view that the pictures, the previews and the ghost come from.
TEST(shape_commands, the_view_gives_every_side_or_why_not) {
    const Desk desk;
    const auto nut = desk.view("hex-nut-metric", "M3");
    EXPECT_EQ(*nut.member("name")->as<std::string>(), "Hex nut (metric) M3");
    for (const auto *name : {"top", "front", "side"}) {
        ASSERT_NE(side(nut, name).member("entities"), nullptr) << name;
        EXPECT_FALSE(*side(nut, name).member("heldAsOne")->as<bool>());
    }
    const auto with = desk.view("hex-nut-metric", "M3", R"(,"inner":true)");
    EXPECT_GT(side(with, "top").member("entities")->as<json::Array>()->size(), side(nut, "top").member("entities")->as<json::Array>()->size());

    // A disc too thin to have an outline from the front says so.
    const auto thin = changed(builtin("disc-magnet"), [](json::Value &file) {
        for (auto &feature : std::get<json::Array>(at(at(file, "part"), "features").content))
            if (*at(feature, "type").as<std::string>() == "extrude") {
                std::get<json::Object>(feature.content).erase("formulas");
                at(at(feature, "params"), "distance") = json::Value{0.005};
            }
    });
    const auto args = *json::parse("{" + OPEN + R"(,"file":)" + json::write(json::Value{thin}) + "}");
    const auto seen = core::views().at("part_shapes").read(desk.session, args);
    EXPECT_EQ(schema::check(seen, *schema::definition("view:part_shapes")).value_or(""), "");
    EXPECT_NE(side(seen, "top").member("entities"), nullptr);
    ASSERT_NE(side(seen, "front").member("refused"), nullptr);
    EXPECT_FALSE(side(seen, "front").member("refused")->as<std::string>()->empty());
    Desk other;
    EXPECT_EQ(other.bring_file("add_part_shape", thin, builtin("disc-magnet").sizes.front().name, R"("side":"front")"), *side(seen, "front").member("refused")->as<std::string>());
    EXPECT_TRUE(other.sketch().entities.empty());
}

// What cannot be brought in is refused with the reason, and changes nothing.
TEST(shape_commands, what_is_wrong_is_refused) {
    Desk desk;
    EXPECT_NE(desk.bring("add_part_shape", "hex-nut-metric", "M99", R"("side":"top")"), "");
    EXPECT_NE(desk.bring("show_part_shape", "hex-nut-metric", "M3", R"("side":"top","settings":{"nonsense":"1"})"), "");
    EXPECT_NE(desk.bring_file("add_part_shape", "{}", "", R"("side":"top")"), "");
    EXPECT_TRUE(desk.sketch().entities.empty());
    EXPECT_TRUE(desk.session.document().snapshot()->library.empty());
    const auto seen = core::views().at("part_shapes").read(desk.session, *json::parse("{" + OPEN + R"(,"file":"{}"})"));
    EXPECT_NE(seen.member("problem"), nullptr);
}
