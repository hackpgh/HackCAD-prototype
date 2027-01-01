// Whether the springs of a lift mechanism fit what they lift (R-MOT-015), without the screen.
#include "core/assembly/lift_check.h"
#include "core/stock/density.h"
#include "core/stock/library.h"

#include <algorithm>
#include <numbers>
#include <string>
#include <utility>

#include <gtest/gtest.h>

#include "lift_work.h"

namespace {

using lift_work::Bench;
using lift_work::changed_spring;
using lift_work::HEAVY;
using lift_work::in_quotes;
using lift_work::LB;
using lift_work::LIGHT;
using lift_work::number_of;
using lift_work::shifted;
using lift_work::text_of;
using library_work::builtin;

bool has(const std::string &text, const std::string &part) { return text.find(part) != std::string::npos; }

} // namespace

// TC-1: a panel of 10.2 lb on springs for 14 to 22 lb, with the light-duty one in the library.
TEST(lift_check, a_light_panel_is_said_to_rise_and_the_light_mechanism_suggested) {
    Bench bench;
    bench.coffee_table(10.2);
    const auto check = bench.check();
    EXPECT_EQ(text_of(check, "result"), "poor") << json::write(check);
    EXPECT_TRUE(has(text_of(check, "words"), "would rise a little on its own")) << text_of(check, "words");
    EXPECT_EQ(text_of(check, "weight"), "10.2 lb");
    EXPECT_EQ(text_of(check, "range"), "14 to 22 lb");
    EXPECT_EQ(number_of(check, "number"), 2);
    EXPECT_EQ(text_of(check, "lifts"), "Lift panel");
    const auto &suggestion = *check.member("suggestion");
    EXPECT_EQ(text_of(suggestion, "id"), LIGHT);
    EXPECT_EQ(text_of(suggestion, "words"), "Use Lift-top mechanism, light-duty (its range includes 10.2 lb)");
    EXPECT_EQ(bench.listed(), "Lift panel") << "neither the apron nor the mechanisms";
    EXPECT_EQ(bench.listed("rules"), "Set back 1 1/2 in from the front edge, Base plates on the inside of the side aprons");
    const auto notes = bench.listed("notes");
    EXPECT_TRUE(has(notes, "example with made-up figures")) << notes;
    EXPECT_TRUE(has(notes, "average densities")) << notes;
    EXPECT_TRUE(has(notes, "What will stand on it later isn't counted")) << notes;
}

// TC-2: both sides of every limit. The ends belong to the range, and half of the lower end is not yet "springs up".
TEST(lift_check, every_limit_has_its_colour_and_its_words) {
    struct Case {
        double pounds;
        const char *result, *words;
    };
    for (const auto &[pounds, result, words] : {Case{6.9, "bad", "would spring up"}, Case{7.0, "poor", "rise a little"}, Case{13.9, "poor", "rise a little"},
                                                Case{14.0, "good", "Good match"}, Case{22.0, "good", "Good match"}, Case{22.1, "bad", "may fall when you let go"}}) {
        Bench bench;
        bench.coffee_table(pounds);
        EXPECT_EQ(bench.result(), result) << pounds;
        EXPECT_TRUE(has(bench.words(), words)) << pounds << ": " << bench.words();
    }
    // A weight just outside is never written as the end of the range.
    Bench bench;
    bench.coffee_table(22.04);
    EXPECT_EQ(bench.result(), "bad");
    EXPECT_EQ(bench.weight(), "22.04 lb");
}

// TC-3: volume times density, with what is fixed to it and without references.
TEST(lift_check, the_weight_is_that_of_all_that_is_fixed_to_the_panel) {
    Bench bench;
    bench.coffee_table(15);
    bench.act("set_units", R"({"units":"mm"})");
    const auto part = bench.box("Panel", 500, 19, 300);
    bench.dense(part, 700);
    const auto old = bench.panel;
    bench.act("delete_instances", R"({"instances":[)" + in_quotes(old) + "]}");
    bench.panel = bench.place(part, shifted(0, 60, 0));
    for (const auto &lifter : {bench.one, bench.other})
        bench.join("fastened", bench.plate(lifter), bench.under(bench.panel));
    bench.on_top("Handle", 1);
    const auto laptop = bench.on_top("Laptop", 2);
    bench.act("set_instance", R"({"instance":)" + in_quotes(laptop) + R"(,"mode":"reference"})");
    const auto check = bench.check();
    EXPECT_NEAR(number_of(check, "least"), 2.995, 0.01 * 2.995) << json::write(check);
    EXPECT_NEAR(number_of(check, "most"), 2.995, 0.01 * 2.995);
    EXPECT_EQ(bench.weight(), "3 kg");
    EXPECT_EQ(bench.listed(), "Panel, Handle");
    EXPECT_TRUE(has(bench.listed("notes"), "only shown as a reference: Laptop")) << bench.listed("notes");

    const auto knob = bench.on_top("Knob");
    bench.cut_from(assembly::find(bench.model(), knob)->source, "Metal");
    EXPECT_EQ(bench.weight(), "weight unknown: Knob");
    EXPECT_EQ(bench.result(), "none");
    EXPECT_EQ(bench.words(), "Weight unknown. Set a material for Knob.");
    EXPECT_EQ(bench.check().member("least"), nullptr) << "no number that is too small";
}

// TC-5: nothing in the library fits.
TEST(lift_check, without_a_mechanism_that_fits_it_says_what_to_look_for) {
    Bench bench;
    bench.coffee_table(40);
    const auto check = bench.check();
    EXPECT_EQ(text_of(check, "result"), "bad");
    const auto &suggestion = *check.member("suggestion");
    EXPECT_EQ(suggestion.member("id"), nullptr);
    EXPECT_EQ(text_of(suggestion, "words"), "No lift-top mechanism in the library fits. Look for one with a stated range that includes 40 lb for a pair.");
}

TEST(lift_check, of_two_that_fit_the_one_whose_middle_is_nearer_is_suggested) {
    Bench bench;
    bench.coffee_table(10.2);
    const auto choice = [](const char *id, double least, double most, double pieces = 2, const char *kind = "lift-top mechanism") {
        return std::string(R"({"id":")") + id + R"(","size":"one","name":")" + id + R"(","kind":")" + kind + R"(","pattern":"","least":)" + std::to_string(least) +
               R"(,"most":)" + std::to_string(most) + R"(,"unit":"lb","pieces":)" + std::to_string(pieces) + R"(,"example":false})";
    };
    const auto suggested = [&](const std::string &choices) { return text_of(*bench.check(R"({"choices":[)" + choices + "]}").member("suggestion"), "id"); };
    EXPECT_EQ(suggested(choice("wide", 4, 12) + "," + choice("near", 8, 13)), "near");
    EXPECT_EQ(suggested(choice("near", 8, 13) + "," + choice("wide", 4, 12)), "near");
    EXPECT_EQ(suggested(choice("single", 8, 13, 1) + "," + choice("hinge", 8, 13, 2, "lid stay")), "") << "another kind, or a range for another number";
}

// TC-6: a range for a pair says nothing of one, and the other way round.
TEST(lift_check, one_of_a_pair_never_gets_a_colour) {
    Bench bench;
    bench.coffee_table(15);
    EXPECT_EQ(bench.result(), "good");
    bench.act("delete_instances", R"({"instances":[)" + in_quotes(bench.other) + "]}");
    EXPECT_EQ(bench.result(), "none");
    EXPECT_TRUE(has(bench.words(), "stated for a pair, but 1 mechanism lifts Lift panel")) << bench.words();
}
TEST(lift_check, a_range_for_one_is_counted_for_each) {
    Bench bench;
    bench.coffee_table(15, changed_spring(HEAVY, "pieces", json::Value{1.0}));
    EXPECT_EQ(text_of(bench.check(), "range"), "28 to 44 lb");
    EXPECT_EQ(bench.result(), "poor");
    EXPECT_TRUE(has(bench.listed("notes"), "The range is counted 2 times")) << bench.listed("notes");
}
TEST(lift_check, two_kinds_together_have_no_range) {
    Bench bench;
    bench.coffee_table(15);
    bench.act("delete_instances", R"({"instances":[)" + in_quotes(bench.other) + "]}");
    bench.under_panel(builtin(LIGHT).text, 250);
    EXPECT_EQ(bench.result(), "none");
    EXPECT_TRUE(has(bench.words(), "Different mechanisms lift the same part")) << bench.words();
}

// What a stock says: one density, or a range of them. A result only when the whole range gives the same one.
TEST(lift_check, a_material_with_a_range_gives_a_result_only_when_both_ends_agree) {
    const auto of = [](const std::string &material, double thick) {
        Bench bench;
        bench.coffee_table(15);
        bench.act("set_weight", R"({"part":)" + in_quotes(bench.panel_part) + R"(,"clear":true})");
        bench.cut_from(bench.panel_part, material, thick);
        return std::pair(text_of(bench.check(), "result"), text_of(bench.check(), "words"));
    };
    EXPECT_EQ(of("Cherry", 18).first, "bad") << "600 x 400 x 18 mm of cherry: 5.3 lb";
    EXPECT_EQ(of("MDF", 18).second.substr(0, 31), "The weight is somewhere between") << "5.7 to 7.6 lb, on both sides of 7";
    EXPECT_EQ(of("Unobtainium", 18).second, "Weight unknown. Set a material for Lift panel.");
}
TEST(lift_check, every_density_says_where_it_comes_from) {
    for (const auto &one : stock::densities()) {
        EXPECT_TRUE(one.least > 0 && one.most >= one.least) << one.material;
        EXPECT_TRUE(has(std::string(one.source), "checked 20")) << one.material;
    }
}

// TC-7: a weight that was typed holds for the part as it was.
TEST(lift_check, a_typed_weight_ends_when_the_part_changes) {
    Bench bench;
    bench.coffee_table(15);
    EXPECT_EQ(bench.result(), "good");
    bench.act("edit_extrude", R"({"feature":"extrude-2","distance":300})");
    EXPECT_EQ(bench.result(), "none");
    EXPECT_TRUE(has(bench.words(), "has changed since it was weighed")) << bench.words();
}
TEST(lift_check, a_typed_density_goes_along_with_the_shape) {
    Bench bench;
    bench.coffee_table(15);
    bench.dense(bench.panel_part, 1000);
    EXPECT_NEAR(number_of(bench.check(), "least"), 4.32, 1e-6);
    bench.act("edit_extrude", R"({"feature":"extrude-2","distance":800})");
    EXPECT_NEAR(number_of(bench.check(), "least"), 8.64, 1e-6);
    EXPECT_EQ(bench.result(), "good");
}
TEST(lift_check, weights_that_cannot_be_are_refused) {
    Bench bench;
    const auto part = bench.box("Panel", 10, 10, 10);
    const auto said = [&](const std::string &more) { return bench.refused("set_weight", R"({"part":)" + in_quotes(part) + "," + more + "}"); };
    EXPECT_NE(said(R"("kg":0)"), "");
    EXPECT_TRUE(has(said(R"("kg":2000)"), "at most 1,000 kg"));
    EXPECT_TRUE(has(said(R"("density":30000)"), "at most 25,000"));
    EXPECT_TRUE(has(said(R"("kg":1,"density":700)"), "Give one of"));
    EXPECT_EQ(said(R"("density":700)"), "");
    EXPECT_NE(bench.model().parts.back()->weight, nullptr);
    bench.undo();
    EXPECT_EQ(bench.model().parts.back()->weight, nullptr);
}

// TC-6: nothing that is there may be left out without a word.
TEST(lift_check, a_part_that_rests_on_the_panel_without_a_joint_stops_the_result) {
    Bench bench;
    bench.coffee_table(15);
    const auto part = bench.box("Vase", 50, 200, 50);
    bench.weighs(part, 3);
    const auto vase = bench.place(part, shifted(100, 78, 100));
    EXPECT_EQ(bench.result(), "none") << json::write(bench.check());
    EXPECT_TRUE(has(bench.words(), "Vase touches Lift panel but isn't joined")) << bench.words();
    bench.act("set_instance", R"({"instance":)" + in_quotes(vase) + R"(,"hidden":true})");
    EXPECT_EQ(bench.result(), "none") << "hiding it does not take it off";
}
TEST(lift_check, a_hinge_to_the_frame_carries_a_part_of_the_weight) {
    Bench bench;
    bench.coffee_table(15);
    using assembly::solver::Type;
    const auto hinged = bench.tied(Type::revolute, bench.apron, bench.panel);
    EXPECT_EQ(hinged.result(), "none");
    EXPECT_TRUE(has(hinged.words(), "carries only a part of the weight")) << hinged.words();
    const auto guided = bench.tied(Type::slider, bench.apron, bench.panel);
    EXPECT_EQ(guided.result(), "good") << guided.words();
    EXPECT_TRUE(has(guided.listed("notes"), "taken to carry no weight")) << guided.listed("notes");
    const auto stuck = bench.tied(Type::fastened, bench.apron, bench.panel);
    for (const auto &one : stuck.checks())
        EXPECT_EQ(text_of(one, "result"), "none");
    EXPECT_TRUE(has(text_of(stuck.checks().front(), "words"), "so nothing can move"));
}
TEST(lift_check, a_mechanism_that_nothing_carries_stops_the_result) {
    Bench bench;
    bench.coffee_table(15);
    EXPECT_EQ(bench.result(), "good");
    bench.act("delete_instances", R"({"instances":[)" + in_quotes(bench.model().instances.back()->id) + "]}");
    EXPECT_EQ(bench.result(), "none");
    EXPECT_TRUE(has(bench.words(), "isn't joined to what carries it")) << bench.words();
}
// What hangs on the panel by a joint that lets it move is lifted with it.
TEST(lift_check, what_hangs_on_the_panel_counts_and_on_both_it_counts_in_part) {
    Bench bench;
    bench.coffee_table(15);
    const auto part = bench.box("Flap", 50, 50, 10);
    bench.weighs(part, 1);
    const auto flap = bench.place(part, shifted(2000, 0, 0));
    using assembly::solver::Type;
    const auto hanging = bench.tied(Type::revolute, bench.panel, flap);
    EXPECT_EQ(hanging.listed(), "Lift panel, Flap");
    EXPECT_NEAR(number_of(hanging.check(), "least"), 15 * LB + 1, 1e-6);
    const auto both = hanging.tied(Type::revolute, bench.apron, flap);
    const auto check = both.check();
    EXPECT_NEAR(number_of(check, "least"), 15 * LB, 1e-6) << json::write(check);
    EXPECT_NEAR(number_of(check, "most"), 15 * LB + 1, 1e-6);
    EXPECT_EQ(text_of(check, "result"), "good") << "with or without it";
}
TEST(lift_check, parts_held_by_a_rule_and_copies_in_a_sub_assembly_count) {
    Bench bench;
    bench.coffee_table(15);
    const auto part = bench.box("Cleat", 40, 10, 20);
    bench.weighs(part, 0.25);
    const auto first = bench.place(part, shifted(300, 150, 100));
    bench.hold("distance", {bench.under(first), bench.top(bench.panel)}, R"(,"value":0)");
    EXPECT_EQ(bench.listed(), "Lift panel, Cleat") << bench.words();
    EXPECT_NEAR(number_of(bench.check(), "least"), 15 * LB + 0.25, 1e-6);

    const auto two = bench.on_top("Rail", 0.5);
    const auto more = bench.place(part, shifted(20, 88, 300));
    bench.join("fastened", bench.top(two), bench.under(more));
    EXPECT_NEAR(number_of(bench.check(), "least"), 15 * LB + 1, 1e-6) << bench.listed();
    bench.act("create_assembly", R"({"name":"Ledge","instances":[)" + in_quotes(two) + "," + in_quotes(more) + "]}");
    EXPECT_NEAR(number_of(bench.check(), "least"), 15 * LB + 1, 1e-6) << bench.listed() << bench.words();
    EXPECT_EQ(bench.result(), "good");
}
// A part that is made from a linked sketch (R-SKT-043) weighs what the source makes of it.
TEST(lift_check, a_part_from_a_linked_sketch_follows_its_source) {
    Bench bench;
    bench.coffee_table(15);
    const auto source = bench.box("Template", 60, 60, 5);
    bench.act("add_sketch", R"({"part":)" + in_quotes(source) + R"(,"attachment":{"plane":"top","offset":5},"entities":[)"
        R"({"id":"circle-1","kind":"circle","center":[30,30],"radius":10}],"constraints":[{"id":"rule-1","type":"diameter","refs":[{"entity":"circle-1"}],"value":20}]})");
    const auto drawn = bench.model().parts.back()->features.back()->id;
    bench.act("create_part", R"({"name":"Cap"})");
    const auto cap = bench.model().parts.back()->id;
    bench.act("copy_sketch", R"({"linked":true,"from":)" + in_quotes(drawn) + R"(,"part":)" + in_quotes(cap) + R"(,"attachment":{"plane":"top"}})");
    bench.act("add_extrude", R"({"part":)" + in_quotes(cap) + R"(,"sketch":)" + in_quotes(bench.model().parts.back()->features.back()->id) + R"(,"regions":["circle-1"],"distance":10})");
    bench.dense(cap, 8000);
    const auto stands = bench.place(cap, shifted(300, 78, 100));
    auto with = bench.tied(assembly::solver::Type::fastened, bench.panel, stands);
    const auto disc = [](double radius) { return std::numbers::pi * radius * radius * 10 * 1e-9 * 8000; };
    EXPECT_NEAR(number_of(with.check(), "least"), 15 * LB + disc(10), 0.01 * disc(10)) << json::write(with.check());
    with.act("change_rule", R"({"feature":)" + in_quotes(drawn) + R"(,"rule":"rule-1","value":60})");
    EXPECT_NEAR(number_of(with.check(), "least"), 15 * LB + disc(30), 0.01 * disc(30)) << json::write(with.check());
    EXPECT_EQ(with.listed(), "Lift panel, Cap");
}
TEST(lift_check, a_whole_table_in_a_sub_assembly_is_checked_as_well) {
    Bench bench;
    bench.coffee_table(15);
    const auto before = bench.check();
    bench.act("create_assembly", R"({"name":"Table","instances":[)" + in_quotes(bench.apron) + "," + in_quotes(bench.one) + "," + in_quotes(bench.other) + "," + in_quotes(bench.panel) + "]}");
    const auto after = bench.check();
    EXPECT_EQ(text_of(after, "result"), "good") << json::write(after);
    EXPECT_EQ(number_of(after, "least"), number_of(before, "least"));
    EXPECT_EQ(text_of(after, "weight"), "15 lb");
}
TEST(lift_check, a_mechanism_that_is_joined_to_nothing_says_so) {
    Bench bench;
    bench.from_shelf(builtin(HEAVY).text);
    EXPECT_EQ(bench.result(), "none");
    EXPECT_TRUE(has(bench.words(), "isn't joined to what it lifts")) << bench.words();
    EXPECT_FALSE(has(bench.words(), "  "));
}
TEST(lift_check, a_bought_part_shown_as_a_reference_stops_the_result) {
    Bench bench;
    bench.coffee_table(15);
    const auto motor = bench.from_shelf(builtin("gear-motor-n20").text, shifted(300, 120, 300));
    bench.join("fastened", bench.top(bench.panel), bench.face(motor, {0, 0, -1}));
    EXPECT_EQ(bench.result(), "none") << json::write(bench.check());
    bench.act("set_instance", R"({"instance":)" + in_quotes(motor) + R"(,"mode":"reference"})");
    EXPECT_EQ(bench.result(), "none") << json::write(bench.check());
    EXPECT_TRUE(has(bench.words(), "only shown as a reference")) << bench.words();
}

// C8: another mechanism in the place of the old ones.
TEST(lift_swap, the_suggested_mechanism_takes_the_place_with_its_joints) {
    Bench bench;
    bench.coffee_table(10.2);
    const auto before = bench.model();
    const auto stood = bench.origin(bench.other);
    EXPECT_EQ(bench.swapped(builtin(LIGHT).text, {bench.one, bench.other}), "");
    EXPECT_EQ(bench.result(), "good") << bench.words();
    EXPECT_EQ(text_of(bench.check(), "name"), "Lift-top mechanism, light-duty");
    const auto after = bench.model();
    EXPECT_EQ(after.mates.size(), before.mates.size());
    EXPECT_EQ(after.parts.size(), before.parts.size()) << "the old one is nowhere any more";
    EXPECT_EQ(bench.origin(bench.other), stood);
    for (const auto &mate : after.mates)
        EXPECT_NE(text_of(bench.shown(mate->id), "state"), "lost");
    EXPECT_TRUE(has(assembly::find(after, bench.one)->name, "light-duty")) << assembly::find(after, bench.one)->name;
    bench.undo();
    EXPECT_EQ(bench.result(), "poor") << "one step of undo";
}
TEST(lift_swap, one_that_stands_elsewhere_too_stays_there) {
    Bench bench;
    bench.coffee_table(10.2);
    const auto spare = bench.place(assembly::find(bench.model(), bench.one)->source, shifted(3000, 0, 0));
    EXPECT_EQ(bench.swapped(builtin(LIGHT).text, {bench.one, bench.other}), "");
    const auto checks = bench.apart("lift_checks");
    const auto &all = *checks.member("checks")->as<json::Array>();
    ASSERT_EQ(all.size(), 2U);
    for (const auto &one : all) {
        const bool is_spare = *one.member("instances")->as<json::Array>()->front().as<std::string>() == spare;
        EXPECT_EQ(text_of(one, "name"), is_spare ? "Lift-top mechanism, spring assist" : "Lift-top mechanism, light-duty");
        EXPECT_EQ(text_of(one, "result"), is_spare ? "none" : "good") << json::write(one);
    }
}
TEST(lift_swap, other_holes_take_the_joints_away) {
    Bench bench;
    bench.coffee_table(10.2);
    const auto other = changed_spring(LIGHT, "pattern", json::Value{std::string("three holes")});
    EXPECT_EQ(bench.swapped(other, {bench.one, bench.other}), "");
    EXPECT_TRUE(bench.model().mates.empty());
    EXPECT_EQ(text_of(bench.apart("lift_checks").member("checks")->as<json::Array>()->front(), "result"), "none");
}
TEST(lift_swap, what_is_no_such_mechanism_is_refused) {
    Bench bench;
    bench.coffee_table(10.2);
    EXPECT_TRUE(has(bench.swapped(builtin("ball-bearing-608").text, {bench.one}), "no springs with a stated range"));
    EXPECT_TRUE(has(bench.swapped(builtin(LIGHT).text, {bench.panel}), "is not a mechanism"));
    EXPECT_EQ(bench.swapped(builtin(LIGHT).text, {}), "`args.instances` is empty.");
}
