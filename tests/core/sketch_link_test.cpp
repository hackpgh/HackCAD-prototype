// Linked instances of a sketch: they follow their source, keep their last shape without it, can be moved and unlinked, and are refused
// where they would be built from themselves (R-SKT-043, R-SKT-044), without the screen.
#include "core/attach/attachment.h"
#include "core/attach/copies.h"
#include "core/attach/links.h"
#include "core/bodies.h"
#include "core/history/history.h"
#include "core/schema.h"
#include "core/session.h"
#include "core/sketch/regions.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <numbers>
#include <random>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "copy_work.h"
#include "mate_work.h"
#include "sketch_fixtures.h"

namespace {

using copy_work::add_sketch;
using copy_work::drawing;
using copy_work::expect_centre;
using fixtures::center;
using mate_work::in_quotes;

const std::string TOP = "region(line-1,line-2,line-3,line-4)/end";
/** The size that sets how distant apart the holes are. */
const std::string SPACING = "c-3";

/** Four holes of 3 mm at the corners of a square of 31 mm, from (-20, -20). */
sketch::Sketch pattern() {
    sketch::Sketch s;
    s.entities = {fixtures::circle("circle-1", -20, -20, 1.5), fixtures::circle("circle-2", 11, -20, 1.5), fixtures::circle("circle-3", 11, 11, 1.5),
                  fixtures::circle("circle-4", -20, 11, 1.5), fixtures::line("line-1", -20, -20, 11, -20), fixtures::line("line-2", -20, -20, -20, 11)};
    s.entities[4].construction = s.entities[5].construction = true;
    fixtures::hold(s, center("circle-1"));                                          // c-1
    fixtures::rule(s, "coincident", {center("circle-1"), fixtures::start("line-1")}); // c-2
    fixtures::rule(s, "length", {fixtures::whole("line-1")}, 31);                   // c-3
    fixtures::rule(s, "coincident", {center("circle-1"), fixtures::start("line-2")});
    fixtures::rule(s, "coincident", {center("circle-2"), fixtures::end("line-1")});
    fixtures::rule(s, "coincident", {center("circle-4"), fixtures::end("line-2")});
    fixtures::rule(s, "horizontal", {fixtures::whole("line-1")});
    fixtures::rule(s, "vertical", {fixtures::whole("line-2")});
    fixtures::rule(s, "equal", {fixtures::whole("line-1"), fixtures::whole("line-2")});
    fixtures::rule(s, "horizontal", {center("circle-4"), center("circle-3")});
    fixtures::rule(s, "vertical", {center("circle-2"), center("circle-3")});
    for (const char *other : {"circle-2", "circle-3", "circle-4"})
        fixtures::rule(s, "equal", {fixtures::whole("circle-1"), fixtures::whole(other)});
    return s;
}

/** Plate with "Hole pattern" on its top, sketch-1, and other blocks of 60 x 60 x 5 mm that can take it. */
struct Shop : mate_work::Bench {
    std::vector<std::string> instances;

    explicit Shop(const std::vector<std::string> &others = {}) {
        box("Plate", 60, 60, 5);
        run(*this, add_sketch("part-1", top_of("part-1"), pattern()));
        act("rename_feature", R"({"feature":"sketch-1","name":"Hole pattern"})");
        cut("part-1", "sketch-1");
        for (const auto &name : others)
            instances.push_back(give(name));
    }
    std::string block_of(const std::string &part) const {
        for (const auto &one : model().parts)
            if (one->id == part)
                for (const auto &feature : one->features)
                    if (feature->type == "extrude")
                        return feature->id;
        return {};
    }
    std::string top_of(const std::string &part) const {
        const auto block = block_of(part);
        return R"({"face":{"feature":)" + in_quotes(block) + R"(,"path":)" + in_quotes(block + "/" + TOP) + "}}";
    }
    std::string link(const std::string &part, const std::string &from, const std::string &attachment, const std::string &more = {}) const {
        return commands::make("copy_sketch", R"({"linked":true,"from":)" + in_quotes(from) + R"(,"part":)" + in_quotes(part) + R"(,"attachment":)" + attachment +
                                                 more + "}");
    }
    /** Cuts all four holes of a sketch through its part. */
    void cut(const std::string &part, const std::string &sketch) {
        act("add_extrude", R"({"part":)" + in_quotes(part) + R"(,"sketch":)" + in_quotes(sketch) +
                               R"(,"regions":["circle-1","circle-2","circle-3","circle-4"],"distance":5,"reverse":true,"operation":"cut"})");
    }
    std::string last(const std::string &part) const {
        for (const auto &one : model().parts)
            if (one->id == part)
                return one->features.back()->id;
        return {};
    }
    /** A block with an instance of the pattern and its holes; the ID of the instance. */
    std::string give(const std::string &name) {
        const auto part = box(name, 60, 60, 5);
        run(*this, link(part, "sketch-1", top_of(part), R"(,"position":[-20,-20],"anchor":{"kind":"centre","entity":"circle-1"})"));
        const auto made = last(part);
        cut(part, made);
        return made;
    }
    void space(double value) { act("change_rule", R"({"feature":"sketch-1","rule":)" + in_quotes(SPACING) + R"(,"value":)" + std::to_string(value) + "}"); }
    double volume(const std::string &part) const { return volume_of(model(), block_of(part)); }
    static double volume_of(const core::Model &model, const std::string &body) {
        const auto found = core::shape(model, body);
        EXPECT_TRUE(found && *found) << body;
        return found && *found ? kernel::volume_and_box(**found)->volume : 0;
    }
    /** How distant apart the first two holes are, and the centre of the third. */
    double apart(const std::string &sketch) const {
        const auto drawn = drawing(model(), sketch);
        const auto &a = drawn.find("circle-1")->numbers, &b = drawn.find("circle-2")->numbers;
        return std::hypot(b[0] - a[0], b[1] - a[1]);
    }
    json::Value sketches(const std::string &args = "{}") const {
        const auto seen = core::attach::read_sketches(*this, *json::parse(args));
        EXPECT_EQ(schema::check(*json::parse(args), *schema::definition("query:sketches")).value_or(""), "");
        EXPECT_EQ(schema::check(seen, *schema::definition("view:sketches")).value_or(""), "") << json::write(seen);
        return seen;
    }
    json::Value listed(const std::string &sketch, const std::string &args = "{}") const {
        const auto all = sketches(args);
        for (const auto &one : *all.member("sketches")->as<json::Array>())
            if (assembly_work::text_of(one, "id") == sketch)
                return one;
        ADD_FAILURE() << "no sketch " << sketch;
        return {};
    }
    std::string chip(const std::string &sketch, const char *name) const {
        const auto one = listed(sketch);
        const auto *link = one.member("link");
        return link ? assembly_work::text_of(*link, name) : std::string();
    }
    bool linked(const std::string &sketch) const { return core::attach::link_of(*params_fixtures::feature(document(), sketch)).has_value(); }
    std::string text() const { return core::write(model()); }
    std::string said(const std::string &command) { return refusal(*this, command); }
};

const double FULL = 60.0 * 60 * 5;
const double HOLES = 4 * std::numbers::pi * 1.5 * 1.5 * 5;

} // namespace

// R-SKT-043 C1, C2, TC-1 without the screen: one pattern in three other parts; the spacing changes in all of them in one step.
TEST(sketch_link, a_change_of_the_source_reaches_every_part) {
    Shop shop({"Bracket", "Cover", "Lid"});
    for (const char *part : {"part-1", "part-2", "part-3", "part-4"})
        EXPECT_NEAR(shop.volume(part), FULL - HOLES, 1e-3) << part;
    const auto before = shop.text();
    shop.space(35);
    for (const auto &one : shop.instances) {
        EXPECT_NEAR(shop.apart(one), 35, 1e-6) << one;
        EXPECT_NEAR(drawing(shop.model(), one).find("circle-3")->numbers[1], 15, 1e-6);
    }
    EXPECT_NEAR(shop.volume("part-4"), FULL - HOLES, 1e-3);
    const auto linked = shop.listed("sketch-1");
    EXPECT_EQ(json::write(*linked.member("linkedBy")->member("parts")),
              R"([{"id":"part-2","name":"Bracket"},{"id":"part-3","name":"Cover"},{"id":"part-4","name":"Lid"}])");
    shop.undo();
    EXPECT_EQ(shop.text(), before) << "the source and its instances in one step";
    shop.redo();
    EXPECT_NEAR(shop.apart(shop.instances[2]), 35, 1e-6);
    // It holds a link and a place, and no size or formula of its own.
    const auto instance = params_fixtures::feature(shop.document(), shop.instances[0]);
    EXPECT_EQ(json::write(instance->params.at("linkedTo")), R"({"name":"Hole pattern","sketch":"sketch-1"})");
    EXPECT_FALSE(instance->params.contains("copiedFrom"));
}

// R-SKT-043 C2: a part that holds no instance keeps the very same steps, so that nothing of it is built again.
TEST(sketch_link, a_change_leaves_other_parts_alone) {
    Shop shop({"Bracket"});
    const auto other = shop.box("Other", 10, 10, 10);
    const auto was = shop.model();
    shop.space(33);
    const auto now = shop.model();
    EXPECT_NE(was.parts[0], now.parts[0]);
    EXPECT_NE(was.parts[1], now.parts[1]);
    EXPECT_EQ(was.parts[2], now.parts[2]);
    // A change of the source that its drawing does not show is none for the instance.
    shop.act("tag_sketch", R"({"feature":"sketch-1","tags":["holes"]})");
    EXPECT_EQ(shop.model().parts[1], now.parts[1]);
    EXPECT_EQ(shop.block_of(other), "extrude-5");
}

// R-SKT-043 C3, C4, TC-2 without the screen: its shape is not changed in it, its place is; the chip names the source.
TEST(sketch_link, only_the_place_of_an_instance_changes) {
    Shop shop({"Bracket"});
    const auto it = shop.instances[0];
    const std::string why = "This sketch is linked to Hole pattern in Plate: change it there, or unlink it";
    const auto feature = R"({"feature":)" + in_quotes(it);
    const auto before = shop.text();
    EXPECT_EQ(shop.refused("change_rule", feature + R"(,"rule":"c-3","value":40})"), why);
    EXPECT_EQ(shop.refused("add_rule", feature + R"(,"type":"diameter","items":[{"entity":"circle-1"}],"value":5})"), why);
    EXPECT_EQ(shop.refused("edit_sketch", feature + R"(,"tool":"trim","points":[[-18.5,-20]],"reach":1})"), why);
    EXPECT_EQ(shop.text(), before);
    shop.act("place_copy", feature + R"(,"rotation":1})");
    const auto turned = drawing(shop.model(), it);
    expect_centre(turned, "circle-1", -20, -20);
    expect_centre(turned, "circle-2", -20, 11);
    expect_centre(turned, "circle-4", -51, -20);
    shop.act("place_copy", feature + R"(,"rotation":0,"mirrored":true,"position":[50,15]})");
    expect_centre(drawing(shop.model(), it), "circle-2", 19, 15);
    shop.space(25);
    expect_centre(drawing(shop.model(), it), "circle-2", 25, 15);
    EXPECT_EQ(shop.chip(it, "name"), "Hole pattern");
    EXPECT_EQ(shop.chip(it, "partName"), "Plate");
    shop.act("rename_feature", R"({"feature":"sketch-1","name":"Motor holes"})");
    EXPECT_EQ(shop.chip(it, "name"), "Motor holes");
    EXPECT_EQ(shop.refused("place_copy", R"({"feature":"sketch-99","rotation":1})").empty(), false);
}

// R-SKT-043 TC-3
TEST(sketch_link, unlinking_changes_no_solid_and_ends_the_following) {
    Shop shop({"Bracket", "Cover", "Lid"});
    shop.space(35);
    const auto lid = shop.volume("part-4");
    const auto it = shop.instances[2];
    const auto before = shop.text();
    shop.act("unlink_sketch", R"({"feature":)" + in_quotes(it) + "}");
    EXPECT_NEAR(shop.volume("part-4"), lid, 1e-9);
    EXPECT_FALSE(shop.linked(it));
    shop.undo();
    EXPECT_EQ(shop.text(), before) << "one undo step";
    shop.redo();
    shop.space(40);
    EXPECT_NEAR(shop.volume("part-4"), lid, 1e-9);
    EXPECT_NEAR(shop.apart(it), 35, 1e-6);
    EXPECT_NEAR(shop.apart(shop.instances[0]), 40, 1e-6);
    EXPECT_NEAR(shop.apart(shop.instances[1]), 40, 1e-6);
    shop.act("change_rule", R"({"feature":)" + in_quotes(it) + R"(,"rule":"c-3","value":20})");
    EXPECT_NEAR(shop.apart(it), 20, 1e-6) << "it can be changed now";
    EXPECT_EQ(shop.refused("unlink_sketch", R"({"feature":)" + in_quotes(it) + "}"), "This sketch is not linked to another one");
}

// R-SKT-043 C7, TC-4: a size of the source without a value; the instances keep their shape and say why.
TEST(sketch_link, a_broken_source_leaves_the_last_shape) {
    Shop shop({"Bracket", "Cover"});
    params_fixtures::run(shop, params_fixtures::add("ways", "1"));
    params_fixtures::run(shop, params_fixtures::add("hole_d", "4 mm / ways", "length"));
    shop.act("add_rule", R"({"feature":"sketch-1","type":"diameter","items":[{"entity":"circle-1"}],"value":"hole_d"})");
    const auto cover = shop.volume("part-3");
    EXPECT_NEAR(cover, FULL - 4 * std::numbers::pi * 4 * 5, 1e-3);
    EXPECT_EQ(shop.chip(shop.instances[1], "problem"), "");
    params_fixtures::run(shop, params_fixtures::edit(params_fixtures::id_of(shop.document(), "ways"), "0"));
    for (const auto &one : shop.instances) {
        EXPECT_NEAR(drawing(shop.model(), one).find("circle-1")->numbers[2], 2, 1e-9);
        const auto problem = shop.chip(one, "problem");
        EXPECT_NE(problem.find("Hole pattern has no value: "), std::string::npos) << problem;
    }
    EXPECT_NEAR(shop.volume("part-3"), cover, 1e-9);
    params_fixtures::run(shop, params_fixtures::edit(params_fixtures::id_of(shop.document(), "ways"), "0.8"));
    EXPECT_EQ(shop.chip(shop.instances[1], "problem"), "");
    EXPECT_NEAR(drawing(shop.model(), shop.instances[1]).find("circle-1")->numbers[2], 2.5, 1e-9);
    // Unlinked, it keeps the name that gives the size.
    shop.act("unlink_sketch", R"({"feature":)" + in_quotes(shop.instances[1]) + "}");
    EXPECT_FALSE(params_fixtures::feature(shop.document(), shop.instances[1])->formulas.empty());
}

// R-SKT-043 C5: an instance of an instance counts and follows, and leads to the sketch that can be changed.
TEST(sketch_link, an_instance_can_be_a_source) {
    Shop shop({"Bracket"});
    const auto part = shop.box("Cover", 60, 60, 5);
    params_fixtures::run(shop, shop.link(part, shop.instances[0], shop.top_of(part), R"(,"rotation":1)"));
    const auto distant = shop.last(part);
    EXPECT_EQ(shop.chip(distant, "root"), "sketch-1");
    EXPECT_EQ(shop.chip(distant, "name"), params_fixtures::feature(shop.document(), shop.instances[0])->name);
    EXPECT_EQ(shop.listed("sketch-1").member("linkedBy")->member("parts")->as<json::Array>()->size(), 2U);
    shop.space(28);
    EXPECT_NEAR(shop.apart(distant), 28, 1e-6);
    // The middle one unlinked, the last one follows that.
    shop.act("unlink_sketch", R"({"feature":)" + in_quotes(shop.instances[0]) + "}");
    shop.space(20);
    EXPECT_NEAR(shop.apart(distant), 28, 1e-6);
    shop.act("change_rule", R"({"feature":)" + in_quotes(shop.instances[0]) + R"(,"rule":"c-3","value":22})");
    EXPECT_NEAR(shop.apart(distant), 22, 1e-6);
}

// R-SKT-044 C5, C6, TC-3 without the screen: the source deleted, every part keeps its holes; one undo brings source and links back.
TEST(sketch_link, deleting_the_source_unlinks_in_one_step) {
    for (const bool whole : {false, true}) {
        Shop shop;
        const auto plain = shop.box("Source", 10, 10, 10);
        params_fixtures::run(shop, add_sketch(plain, R"({"plane":"top"})", pattern()));
        const auto source = shop.last(plain);
        std::vector<std::string> made, parts;
        for (const char *name : {"Bracket", "Cover", "Lid"}) {
            parts.push_back(shop.box(name, 60, 60, 5));
            params_fixtures::run(shop, shop.link(parts.back(), source, shop.top_of(parts.back()), R"(,"position":[0,0],"anchor":{"kind":"outline"})"));
            made.push_back(shop.last(parts.back()));
            shop.cut(parts.back(), made.back());
        }
        const auto before = shop.text();
        if (whole)
            shop.act("delete_part", R"({"part":)" + in_quotes(plain) + "}");
        else
            shop.act("delete_feature", R"({"feature":)" + in_quotes(source) + "}");
        for (std::size_t i = 0; i < 3; ++i) {
            EXPECT_FALSE(shop.linked(made[i]));
            EXPECT_NEAR(shop.volume(parts[i]), FULL - HOLES, 1e-3);
        }
        shop.act("change_rule", R"({"feature":)" + in_quotes(made[0]) + R"(,"rule":"c-3","value":20})");
        EXPECT_NEAR(shop.apart(made[0]), 20, 1e-6);
        shop.undo();
        shop.undo();
        EXPECT_EQ(shop.text(), before);
        EXPECT_TRUE(shop.linked(made[0]));
    }
}

// Saved and opened again, a link still follows; a part deleted with its instance leaves the source as it is.
TEST(sketch_link, is_saved_and_opened) {
    Shop shop({"Bracket", "Cover"});
    shop.act("place_copy", R"({"feature":)" + in_quotes(shop.instances[0]) + R"(,"rotation":3})");
    auto again = core::read(shop.text());
    ASSERT_TRUE(std::holds_alternative<core::Model>(again)) << std::get<core::Refusal>(again).reason;
    EXPECT_EQ(core::write(std::get<core::Model>(again)), shop.text());
    core::Session opened(core::Project{std::get<core::Model>(again), nullptr});
    params_fixtures::run(opened, commands::make("change_rule", R"({"feature":"sketch-1","rule":"c-3","value":20})"));
    shop.space(20);
    EXPECT_EQ(core::write(*opened.document().snapshot()), shop.text());
    shop.act("delete_part", R"({"part":"part-2"})");
    EXPECT_EQ(shop.listed("sketch-1").member("linkedBy")->member("sketches")->as<json::Array>()->size(), 1U);
}

// A file whose source is missing opens, keeps the shape and says so.
TEST(sketch_link, a_lost_source_is_named) {
    Shop shop({"Bracket"});
    auto text = shop.text();
    const auto found = text.find("\"sketch-1\"", text.find("\"linkedTo\""));
    ASSERT_NE(found, std::string::npos);
    text.replace(found, 10, "\"sketch-77\"");
    auto read = core::read(text);
    ASSERT_TRUE(std::holds_alternative<core::Model>(read));
    core::Session opened(core::Project{std::get<core::Model>(read), nullptr});
    const auto view = json::write(core::attach::read_sketches(opened, json::Value{json::Object{}}));
    EXPECT_NE(view.find("Hole pattern is not in this project any more"), std::string::npos) << view;
    const auto first = Shop::volume_of(*opened.document().snapshot(), "extrude-3");
    params_fixtures::run(opened, commands::make("unlink_sketch", R"({"feature":)" + in_quotes(shop.instances[0]) + "}"));
    EXPECT_NEAR(Shop::volume_of(*opened.document().snapshot(), "extrude-3"), first, 1e-9);
}

namespace {

/** Plate with a block, Sketch 4 on its top, and Cover, whose sketch shows Sketch 4 as a reference. */
struct Loop : Shop {
    std::string on_top, over;

    Loop() {
        params_fixtures::run(*this, add_sketch("part-1", top_of("part-1"), fixtures::rectangle(5, 5, 4, 4)));
        on_top = last("part-1");
        act("rename_feature", R"({"feature":)" + in_quotes(on_top) + R"(,"name":"Sketch 4"})");
        params_fixtures::run(*this, commands::part("Cover"));
        params_fixtures::run(*this, add_sketch("part-2", R"({"plane":"top"})", fixtures::rectangle(0, 0, 3, 3)));
        over = last("part-2");
        act("show_overlay", R"({"feature":)" + in_quotes(over) + R"(,"sketch":)" + in_quotes(on_top) + "}");
    }
    std::string loop(const std::string &sketch, const std::string &part) const {
        return assembly_work::text_of(listed(sketch, R"({"into":)" + in_quotes(part) + "}"), "loop");
    }
};

} // namespace

// R-SKT-044 C1, C2, TC-1 without the screen: at a step before the block, what is built from the block cannot be linked; a copy can.
TEST(sketch_link, a_loop_is_refused_with_its_chain) {
    Loop work;
    EXPECT_EQ(work.loop(work.on_top, "part-1"), "");
    EXPECT_EQ(work.loop(work.over, "part-1"), "") << "at the end of Plate all of it is there already";
    work.act("roll_back", R"({"part":"part-1","at":"start"})");
    EXPECT_EQ(work.loop(work.on_top, "part-1"), "This would make a loop: Sketch 4 is built from Extrude 1 in Plate");
    const auto distant = work.loop(work.over, "part-1");
    const auto name = params_fixtures::feature(work.document(), work.over)->name;
    EXPECT_EQ(distant, "This would make a loop: " + name + " is built from Sketch 4 in Plate");
    EXPECT_EQ(work.said(work.link("part-1", work.on_top, R"({"plane":"top"})")), work.loop(work.on_top, "part-1"));
    EXPECT_EQ(work.said(work.link("part-1", work.over, R"({"plane":"top"})")), distant);
    for (const auto &from : {work.on_top, work.over}) // refused copies change nothing, plain ones are made
        EXPECT_EQ(work.refused("copy_sketch", R"({"from":)" + in_quotes(from) + R"(,"part":"part-1","attachment":{"plane":"top"}})"), "");
    EXPECT_EQ(work.loop(work.on_top, "part-2"), "") << "another part may use it";
}

// R-SKT-044 C1: the change that would close the loop later is refused too, whichever command makes it.
TEST(sketch_link, a_loop_closed_from_the_other_side_is_refused) {
    Shop shop({"Bracket"});
    const auto it = shop.instances[0];
    // Bracket is built from the pattern; the pattern cannot lie on Bracket, nor show a sketch that does.
    const auto before = shop.text();
    EXPECT_EQ(shop.refused("attach_sketch", R"({"feature":"sketch-1","attachment":)" + shop.top_of("part-2") + "}"),
              "This would make a loop: Sketch 2 is built from Hole pattern in Plate, and that from Bracket");
    EXPECT_EQ(shop.text(), before);
    params_fixtures::run(shop, add_sketch("part-2", R"({"plane":"top"})", fixtures::rectangle(0, 0, 3, 3)));
    const auto other = shop.last("part-2");
    shop.act("show_overlay", R"({"feature":)" + in_quotes(other) + R"(,"sketch":)" + in_quotes(it) + "}");
    const auto said = shop.refused("show_overlay", R"({"feature":"sketch-1","sketch":)" + in_quotes(other) + "}");
    EXPECT_NE(said, "");
    EXPECT_EQ(shop.refused("show_overlay", R"({"feature":"sketch-1","sketch":)" + in_quotes(it) + "}").empty(), false);
}

// R-SKT-044 C4, TC-2: an instance does not go before what its source is built from.
TEST(sketch_link, an_order_that_would_loop_is_refused) {
    Shop shop; // extrude-1, sketch-1, extrude-2
    params_fixtures::run(shop, add_sketch("part-1", shop.top_of("part-1"), fixtures::rectangle(2, 2, 5, 5)));
    const auto source = shop.last("part-1");
    const auto other = shop.box("Bracket", 60, 60, 5);
    params_fixtures::run(shop, shop.link(other, source, shop.top_of(other)));
    const auto through = shop.last(other);
    params_fixtures::run(shop, shop.link("part-1", through, R"({"plane":"top"})"));
    const auto it = shop.last("part-1");
    const auto before = shop.text();
    const auto why = shop.refused("move_steps", R"({"features":[)" + in_quotes(it) + R"(],"before":"extrude-1"})");
    EXPECT_NE(why.find("Extrude 1"), std::string::npos) << why;
    EXPECT_NE(why.find("its source"), std::string::npos) << why;
    EXPECT_EQ(shop.text(), before);
    EXPECT_EQ(shop.refused("roll_back", R"({"part":"part-1","at":)" + in_quotes(it) + "}"), "");
}

// R-SKT-043 C2 with many copies of a part: a linked sketch in a part that stands in the assembly several times follows for all.
TEST(sketch_link, works_with_copies_and_sub_assemblies) {
    Shop shop({"Bracket"});
    const auto one = shop.place("part-2");
    const auto two = shop.place("part-2", mate_work::shifted(100, 0, 0));
    shop.act("create_assembly", R"({"name":"Pair","instances":[)" + in_quotes(one) + "," + in_quotes(two) + "]}");
    const auto before = shop.text();
    shop.space(20);
    EXPECT_NEAR(shop.apart(shop.instances[0]), 20, 1e-6);
    shop.undo();
    EXPECT_EQ(shop.text(), before);
}

// Random changes of sources, places and links; there and back; every instance is its source moved, whatever came before.
TEST(sketch_link, random_changes_there_and_back) {
    for (unsigned seed = 1; seed <= 4; ++seed) {
        Shop shop({"Bracket", "Cover"});
        std::mt19937 random(seed);
        const auto below = [&](unsigned most) { return random() % most; };
        std::vector<std::string> texts{shop.text()};
        for (int i = 0; i < 60; ++i) {
            std::vector<std::string> all, linked;
            for (const auto &part : shop.model().parts)
                for (const auto &feature : part->features)
                    if (feature->type == "sketch") {
                        all.push_back(feature->id);
                        if (core::attach::link_of(*feature))
                            linked.push_back(feature->id);
                    }
            const auto any = in_quotes(all[below(static_cast<unsigned>(all.size()))]);
            const auto part = "part-" + std::to_string(1 + below(3));
            std::string command;
            switch (below(7)) {
            case 0:
            case 1:
                command = commands::make("change_rule", R"({"feature":)" + any + R"(,"rule":"c-3","value":)" + std::to_string(10 + below(25)) + "}");
                break;
            case 2:
                command = commands::make("place_copy", R"({"feature":)" + any + R"(,"rotation":)" + std::to_string(below(4)) + R"(,"mirrored":)" +
                                                           (below(2) ? "true" : "false") + "}");
                break;
            case 3:
                command = commands::make("unlink_sketch", R"({"feature":)" + any + "}");
                break;
            case 4:
            case 5:
                command = shop.link(part, any.substr(1, any.size() - 2), R"({"plane":"top"})", R"(,"position":[)" + std::to_string(below(30)) + ",3]");
                break;
            default:
                command = commands::make("delete_feature", R"({"feature":)" + any + "}");
            }
            if (all.size() < 3 && command.find("delete_feature") != std::string::npos)
                continue;
            if (shop.said(command).empty() && shop.text() != texts.back())
                texts.push_back(shop.text());
            const auto model = shop.model();
            for (const auto &one : model.parts)
                for (const auto &feature : one->features)
                    if (const auto link = core::attach::link_of(*feature)) {
                        const auto source = params_fixtures::feature(shop.document(), link->sketch);
                        ASSERT_NE(source, nullptr) << feature->id;
                        EXPECT_NEAR(shop.apart(feature->id), shop.apart(link->sketch), 1e-6) << feature->id << " after " << command;
                    }
        }
        EXPECT_GT(texts.size(), 20U);
        for (auto text = std::next(texts.rbegin()); text != texts.rend(); ++text) {
            for (const auto at = shop.text(); shop.text() == at && shop.document().next_step(true);) // a step may set what is there already
                shop.undo();
            ASSERT_EQ(shop.text(), *text) << "seed " << seed;
        }
        for (std::size_t i = 1; i < texts.size(); ++i) {
            for (const auto at = shop.text(); shop.text() == at && shop.document().next_step(false);)
                shop.redo();
            ASSERT_EQ(shop.text(), texts[i]);
        }
        auto again = core::read(shop.text());
        ASSERT_TRUE(std::holds_alternative<core::Model>(again));
        EXPECT_EQ(core::write(std::get<core::Model>(again)), shop.text());
    }
}
