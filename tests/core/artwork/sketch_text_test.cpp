// Text in a sketch through the commands of its tool: R-SKT-042 TC-2, TC-3 and TC-4.
#include "core/artwork/outlines.h"
#include "core/artwork/text.h"
#include "core/attach/attachment.h"
#include "core/attach/views.h"
#include "core/files.h"
#include "core/kernel/measure.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/sketch/figures.h"
#include "core/sketch/regions.h"
#include "core/sketch/sketch.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "core/pattern_work.h"
#include "core/temporary.h"

namespace {

namespace art = core::artwork;

/** A font of this computer with one letter: a bar as high as a capital H and `width` times as wide. */
std::string letters(const std::string &characters, double width = 0.5) {
    json::Array all;
    for (const char c : characters) {
        const auto side = [](double a, double b, double c0, double d) { return json::Value{json::Array{{a}, {b}, {c0}, {d}}}; };
        json::Array outline{side(0, 0, width, 0), side(width, 0, width, 1), side(width, 1, 0, 1), side(0, 1, 0, 0)};
        all.push_back({json::Object{{"char", {std::string(1, c)}}, {"advance", {width + 0.1}}, {"outlines", {json::Array{{std::move(outline)}}}}}});
    }
    return json::write(json::Value{std::move(all)});
}

struct Bench : pattern_work::Work {
    /** A block of 60 x 40 x 5 and an empty sketch on a level plane at its top. */
    Bench() {
        block(0, 0, 60, 40, "5");
        good(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":5},"entities":[],"constraints":[]})"));
    }
    std::string text(const std::string &more) { return command("add_sketch_text", R"({"feature":"sketch-2",)" + more + "}"); }
    std::string edit(const std::string &more) { return command("edit_sketch_text", R"({"feature":"sketch-2","text":"line-1",)" + more + "}"); }
    const core::Feature &feature() const { return *core::attach::feature_of(model(), "sketch-2"); }
    sketch::Sketch drawing() const { return std::get<sketch::Sketch>(sketch::from_json(feature().params)); }
    sketch::Region region() const {
        const auto all = sketch::regions(drawing()).list;
        const auto found = std::find_if(all.begin(), all.end(), [](const sketch::Region &one) { return one.name == "line-1"; });
        return found == all.end() ? sketch::Region{} : *found;
    }
    art::Box box() const {
        art::Box box;
        for (const auto &outline : region().outlines)
            for (const auto &point : outline)
                box.add(kernel::Point2{point.x, point.y});
        return box;
    }
    sketch::Vec anchor() const {
        const auto at = *sketch::position(drawing(), {"line-1", sketch::Spot::start});
        return {at[0], at[1]};
    }
    double volume() const { return measures("extrude-1").volume; }
};

double area_of(const std::string &words, double height) {
    return art::area_of(art::lettering(words, nullptr, art::Align::left).shapes) * height * height;
}

// trace: R-SKT-042.C4, C8
TEST(SketchText, the_view_of_the_sketch_has_its_texts) {
    Bench work;
    EXPECT_EQ(work.text(R"("words":"I H","at":[1,2],"height":8,"align":"right","font":"Bars","letters":)" + letters("I ")), "ok");
    const core::Session session(core::Project{work.model(), nullptr});
    const auto view = core::attach::read_sketch(session, json::Value{json::Object{{"sketch", {std::string("sketch-2")}}}});
    EXPECT_EQ(schema::check(view, *schema::definition("view:sketch")).value_or(""), "");
    const auto &texts = *view.as<json::Object>()->at("texts").as<json::Array>();
    ASSERT_EQ(texts.size(), 1u);
    const auto &text = *texts[0].as<json::Object>();
    EXPECT_EQ(*text.at("line").as<std::string>(), "line-1");
    EXPECT_EQ(*text.at("words").as<std::string>(), "I H");
    EXPECT_EQ(*text.at("font").as<std::string>(), "Bars");
    EXPECT_EQ(*text.at("align").as<std::string>(), "right");
    EXPECT_EQ(json::write(text.at("missing")), R"(["H"])");
}

// trace: R-SKT-042.TC-2
TEST(SketchText, it_is_one_item_that_dimensions_and_parameters_move_turn_and_resize) {
    Bench work;
    ASSERT_EQ(work.parameter("label_h", "6 mm"), "ok");
    ASSERT_EQ(work.text(R"("words":"START","font":"Inter Bold","height":"=label_h","align":"centre","at":[30,10])"), "ok");
    EXPECT_NEAR(work.box().height(), 6, 0.2); // the round letters stand a little out of a line of capitals
    EXPECT_NEAR(work.box().middle().x, 30, 1e-6);
    const auto figures = sketch::figures(work.drawing());
    ASSERT_EQ(figures.size(), 1U);
    EXPECT_EQ(figures[0].name, "Text · START"); // SCR-SKETCH-05.A1
    EXPECT_EQ(figures[0].anchor, (sketch::Ref{"line-1", sketch::Spot::start}));

    ASSERT_EQ(work.command("draw_shape", R"({"feature":"sketch-2","shape":"rectangle","points":[[0,0],[60,40]]})"), "ok");
    std::string edge;
    for (const auto &entity : work.drawing().entities)
        if (entity.kind == sketch::Kind::line && !entity.construction && std::abs(entity.numbers[0]) < 1e-6 && std::abs(entity.numbers[2]) < 1e-6)
            edge = entity.id;
    ASSERT_FALSE(edge.empty());
    ASSERT_EQ(work.command("add_rule", R"({"feature":"sketch-2","type":"distance","items":[{"entity":"line-1","at":"start"},{"entity":")" + edge + R"("}],"value":20})"), "ok");
    ASSERT_EQ(work.edit(R"("turn":90)"), "ok");
    ASSERT_EQ(work.set_parameter("parameter-1", "8 mm"), "ok");

    EXPECT_NEAR(work.anchor().x, 20, 1e-6);
    const auto box = work.box();
    EXPECT_NEAR(box.high.x, 20, 0.15); // the feet of the letters, whose tops point to the left
    EXPECT_NEAR(box.width(), 8, 0.27);
    EXPECT_NEAR(box.middle().y, work.anchor().y, 1e-6);
    EXPECT_GT(box.height(), 3 * box.width());
    // The first letter is at the bottom: the T that follows it has its foot, at 20, above the S.
    EXPECT_NEAR(work.region().area, area_of("START", 8), 1e-6);
    EXPECT_EQ(schema::check(json::Value{work.feature().params}, *schema::definition("feature:sketch")).value_or(""), "");
}

// trace: R-SKT-042.TC-3
TEST(SketchText, a_feature_made_from_it_follows_new_words) {
    Bench work;
    ASSERT_EQ(work.text(R"("words":"STOP","height":10,"at":[8,12])"), "ok");
    const double whole = work.volume();
    ASSERT_EQ(work.command("add_extrude", R"({"part":"part-1","sketch":"sketch-2","regions":["line-1"],"distance":0.25,"operation":"cut","body":"extrude-1","reverse":true})"), "ok");
    EXPECT_NEAR(whole - work.volume(), area_of("STOP", 10) * 0.25, 1e-3 * area_of("STOP", 10) * 0.25);
    ASSERT_EQ(work.edit(R"("words":"HOLD")"), "ok");
    const double hold = area_of("HOLD", 10) * 0.25;
    EXPECT_NEAR(whole - work.volume(), hold, 1e-3 * hold);
    EXPECT_FALSE(work.step("extrude-1", "extrude-2").failure);
    EXPECT_EQ(work.pattern_work::Work::body("extrude-1").solid->unnamed, 0);
    // The step for artwork takes it as well.
    const auto top = pattern_work::Work::face("extrude-1");
    ASSERT_EQ(work.command("edit_sketch_text", R"({"feature":"sketch-2","text":"line-1","words":"HOT"})"), "ok");
    ASSERT_EQ(work.command("delete_feature", R"({"feature":"extrude-2"})"), "ok");
    ASSERT_EQ(work.command("add_artwork", R"({"source":"sketch","sketch":"sketch-2","regions":["line-1"],"depth":0.5,"face":)" + top + "}"), "ok");
    EXPECT_NEAR(whole - work.volume(), area_of("HOT", 10) * 0.5, 1e-3 * area_of("HOT", 10));
}

// trace: R-SKT-042.TC-4
TEST(SketchText, its_outlines_stay_as_they_are_on_a_computer_without_the_font) {
    Bench work;
    ASSERT_EQ(work.text(R"("words":"TIL","font":"Test Sans","height":10.1,"at":[3.3,7.7],"turn":17,"letters":)" + letters("TIL", 1.0 / 3)), "ok");
    const auto was = json::write(json::Value{work.feature().params});
    const auto shown = work.region().outlines;
    const Temporary folder;
    const auto first = folder.path("first.hackcad"), second = folder.path("second.hackcad");
    ASSERT_FALSE(core::save(core::pack(work.model(), nullptr), first));
    auto opened = core::open(first);
    ASSERT_TRUE(std::holds_alternative<core::Project>(opened));
    const auto &model = std::get<core::Project>(opened).model;
    ASSERT_FALSE(core::save(core::pack(model, nullptr), second));
    auto again = core::open(second);
    ASSERT_TRUE(std::holds_alternative<core::Project>(again));
    EXPECT_EQ(json::write(json::Value{core::attach::feature_of(std::get<core::Project>(again).model, "sketch-2")->params}), was);
    const auto text = work.drawing().texts.at(0);
    EXPECT_EQ(text.words, "TIL");
    EXPECT_EQ(text.font, "Test Sans");
    // Its size, place and side need no font; other words do.
    EXPECT_EQ(work.edit(R"("height":12)"), "ok");
    EXPECT_EQ(work.edit(R"("words":"LIT")"), "This computer doesn't have Test Sans. Pick another font to change the words.");
    EXPECT_EQ(work.edit(R"("words":"LIT","font":"Inter Bold")"), "ok");
    EXPECT_FALSE(shown.empty());
}

TEST(SketchText, it_is_refused_when_there_is_nothing_to_draw_or_nothing_to_change) {
    Bench work;
    EXPECT_EQ(work.text(R"("words":"  ","height":10,"at":[0,0])"), "Type the text first.");
    EXPECT_NE(work.text(R"("words":"A","height":0,"at":[0,0])"), "ok");
    ASSERT_EQ(work.command("draw_shape", R"({"feature":"sketch-2","shape":"line","points":[[0,0],[10,0]]})"), "ok");
    EXPECT_EQ(work.edit(R"("words":"B")"), "There is no text there.");
}

TEST(SketchText, it_goes_with_its_line_and_leaves_the_shapes_beside_it_alone) {
    Bench work;
    ASSERT_EQ(work.text(R"("words":"A","height":10,"at":[10,10])"), "ok");
    ASSERT_EQ(work.command("draw_shape", R"({"feature":"sketch-2","shape":"circle","points":[[40,20],[45,20]]})"), "ok");
    EXPECT_EQ(sketch::regions(work.drawing()).list.size(), 2U);
    EXPECT_NE(work.command("edit_sketch", R"({"feature":"sketch-2","tool":"trim","point":[15,10],"reach":1})"), "ok"); // the line of the text
    ASSERT_EQ(work.command("delete_sketch_text", R"({"feature":"sketch-2","text":"line-1"})"), "ok");
    EXPECT_TRUE(work.drawing().texts.empty());
    EXPECT_EQ(sketch::regions(work.drawing()).list.size(), 1U);
    EXPECT_FALSE(work.feature().params.contains("texts"));
}

} // namespace
