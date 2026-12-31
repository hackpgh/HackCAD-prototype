// Machining jobs (R-CAM-001): what a project keeps of them, undo, and a machine that is not there.
#include "cam_work.h"
#include "core/model.h"

#include <memory>

using namespace cam_work;

namespace {

json::Object settings(double depth) { return {{"depth", num(depth)}, {"stepover", num(40)}, {"depthPerPass", num(3.175)}, {"side", text("outside")}, {"feed", num(1500)}}; }

/** The job of R-CAM-001 TC-1. */
struct Table : Mill {
    std::string top = board("Top", {0, 0, 0}, {20, 14, 0.75});
    Table() {
        EXPECT_EQ(add_job(top, shapeoko(), {{"name", text("router-top")}}), "");
        const json::Value tabs{json::Object{{"count", num(4)}, {"width", num(6)}, {"height", num(2)}}};
        auto contour = settings(19.05);
        contour.emplace("tabs", tabs);
        operation("setup-1", "face", {top_of(top)}, settings(1));
        operation("setup-1", "pocket", {top_of(top)}, settings(9.525), {{"tool", text("bit-1-4")}});
        operation("setup-1", "contour", {side_of(top, 1), side_of(top, 2)}, std::move(contour));
        good("add_setup", {{"job", text("job-1")}, {"flip", text("x")}, {"pins", {json::Array{{json::Object{{"x", num(10)}, {"y", num(20)}, {"diameter", num(6.35)}}}}}}});
        operation("setup-2", "drill", {}, settings(5));
        operation("setup-2", "pocket", {}, settings(3), {{"on", {false}}});
    }
    void operation(const std::string &setup, const std::string &type, json::Array geometry, json::Object how, json::Object more = {}) {
        more.merge(json::Object{{"setup", text(setup)}, {"type", text(type)}, {"geometry", {std::move(geometry)}}, {"settings", {std::move(how)}}});
        good("add_operation", std::move(more));
    }
    std::string kept() const { return json::write(cam::to_json(job())); }
};

} // namespace

// trace: R-CAM-001.TC-1, C1, C2, C4, C5
TEST(jobs, a_project_keeps_every_field_and_the_order) {
    const Table table;
    const auto file = core::write(*table.document().snapshot());
    const auto back = core::read(file);
    ASSERT_TRUE(std::holds_alternative<core::Model>(back));
    const auto &job = *std::get<core::Model>(back).jobs.at(0);
    EXPECT_EQ(json::write(cam::to_json(job)), table.kept());
    EXPECT_EQ(job.name, "router-top");
    EXPECT_EQ(job.machine.name, "Shapeoko 3 XL");
    ASSERT_EQ(job.setups.size(), 2U);
    EXPECT_EQ(job.setups[0].name + job.setups[0].flip + job.setups[1].name + job.setups[1].flip, "AnoneBx");
    std::string order;
    for (const auto &setup : job.setups)
        for (const auto &one : setup.operations)
            order += one.id + " " + one.type + "; ";
    EXPECT_EQ(order, "operation-4 pin_holes; operation-1 face; operation-2 pocket; operation-6 pocket; operation-5 drill; operation-3 contour; ");
    EXPECT_EQ(job.setups[0].operations[2].tool, "bit-1-4");
    EXPECT_EQ(job.setups[1].operations[2].geometry.size(), 2U);
    EXPECT_FALSE(job.setups[1].operations[0].on);
    EXPECT_DOUBLE_EQ(job.setups[1].pins.at(0).diameter, 6.35);
    for (const auto *word : {"toolpath", "simulat", "ready"})
        EXPECT_EQ(file.find(word), std::string::npos) << word;
    auto broken = *table.document().snapshot();
    auto without = job;
    without.setups.clear();
    broken.jobs = {std::make_shared<const cam::Job>(without)};
    EXPECT_TRUE(std::holds_alternative<core::Refusal>(core::read(core::write(broken))));
}

// trace: R-CAM-001.TC-2, C3
TEST(jobs, three_changes_and_three_undos_give_the_job_back) {
    Table table;
    const auto before = table.kept();
    table.good("change_operation", {{"operation", text("operation-2")}, {"settings", {json::Object{{"depth", num(6)}}}}});
    EXPECT_DOUBLE_EQ(*table.job().setups[0].operations[2].settings.at("depth").as<double>(), 6);
    EXPECT_DOUBLE_EQ(*table.job().setups[0].operations[2].settings.at("stepover").as<double>(), 40);
    table.good("move_operation", {{"operation", text("operation-2")}, {"to", num(1)}});
    EXPECT_EQ(table.job().setups[0].operations[1].id, "operation-2");
    table.good("delete_setup", {{"setup", text("setup-2")}});
    EXPECT_EQ(table.job().setups.size(), 1U);
    for (int i = 0; i < 3; ++i)
        table.undo();
    EXPECT_EQ(table.kept(), before);
}

// trace: R-CAM-001.TC-3, C6
TEST(jobs, a_machine_that_is_gone_is_named_and_stops_simulating_and_posting) {
    Mill mill;
    auto old = shapeoko();
    old.id = "old-mill";
    old.name = "Old mill";
    ASSERT_EQ(mill.add_job(mill.board("Top", {0, 0, 0}, {20, 14, 0.75}), old), "");
    const auto job = mill.shown({shapeoko()});
    EXPECT_FALSE(*job.member("machine")->member("found")->as<bool>());
    EXPECT_EQ(word(job, "line"), "Old mill · machine missing");
    EXPECT_EQ(word(*job.member("refusals"), "simulate"), "machine missing");
    EXPECT_EQ(word(*job.member("refusals"), "post"), "machine missing");
    EXPECT_EQ(mill.job().machine.name, "Old mill");
    mill.good("change_job", {{"job", text("job-1")}, {"machine", ref("shapeoko-3-xl", "Shapeoko 3 XL")}});
    EXPECT_EQ(word(mill.shown({shapeoko()}), "line"), "Shapeoko 3 XL · 21 × 15 in · fits");
}

// trace: R-CAM-001.C6, C7, R-CAM-004.C2
TEST(jobs, a_machine_that_is_not_ready_can_be_simulated_and_not_posted) {
    Mill mill;
    ASSERT_EQ(mill.add_job(mill.board("Top", {0, 0, 0}, {20, 14, 0.75})), "");
    auto low = shapeoko();
    low.travel[2].reset();
    const auto job = mill.shown({low});
    EXPECT_EQ(word(job, "line"), "Shapeoko 3 XL · 21 × 15 in · fits · not ready: travel Z missing");
    EXPECT_EQ(word(*job.member("refusals"), "simulate"), "");
    EXPECT_EQ(word(*job.member("refusals"), "post"), "not ready: travel Z missing");
}

// trace: R-CAM-001.C2, R-HIST-005.C4
TEST(jobs, an_operation_names_what_it_cuts_on_the_body_of_its_job) {
    Table table;
    const auto other = table.board("Other", {0, 0, 2}, {4, 4, 1});
    EXPECT_EQ(table.refused("add_operation", {{"setup", text("setup-1")}, {"type", text("pocket")}, {"geometry", {json::Array{top_of(other)}}}}),
              "This face is not on the body that the job cuts.");
    const auto job = table.shown({shapeoko()});
    const auto &operations = list(list(job, "setups")[0], "operations");
    EXPECT_EQ(word(operations[1], "state"), "needs_bit");
    EXPECT_EQ(word(operations[2], "state"), "no_toolpath");
    EXPECT_EQ(json::write(*operations[2].member("geometry")), json::write({table.job().setups[0].operations[2].geometry}));
}

// trace: R-CAM-001.C1, C3, C9
TEST(jobs, what_cannot_be_done_is_refused_with_the_reason) {
    Mill mill;
    const auto top = mill.board("Top", {0, 0, 0}, {20, 14, 0.75});
    ASSERT_EQ(mill.add_job(top), "");
    EXPECT_EQ(mill.refused("delete_setup", {{"setup", text("setup-1")}}), "A job needs at least one setup. Delete the job instead.");
    EXPECT_EQ(mill.refused("change_job", {{"job", text("job-1")}, {"zero", zero("top", "front_left")}}), "Nothing of this is different.");
    EXPECT_NE(mill.refused("change_setup", {{"setup", text("setup-9")}, {"flip", text("x")}}), "");
    EXPECT_NE(mill.refused("delete_operation", {{"operation", text("operation-1")}}), "");
    mill.good("delete_job", {{"job", text("job-1")}});
    EXPECT_TRUE(mill.document().snapshot()->jobs.empty());
    EXPECT_EQ(cam::setup_name(0) + cam::setup_name(25) + cam::setup_name(26), "AZAA");
}
