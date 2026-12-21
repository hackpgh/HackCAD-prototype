// STEP files of a project (R-XCH-007), through the C interface and back again.
#include "core/disk.h"
#include "core/json.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/history.h"
#include "core/kernel/measure.h"
#include "core/kernel/rounds.h"
#include "core/kernel/step.h"
#include "core/schema.h"

#include "hackcad/hc_api.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "import_work.h"
#include "mesh_text.h"
#include "step_text.h"
#include "temporary.h"

namespace {

constexpr double TURN = 360;

// A block with a 3 mm fillet, a 10 mm hole and a revolved boss.
kernel::Shape bracket() {
    using step_text::made;
    auto shape = made(kernel::box(60, 40, 10));
    shape = made(kernel::combine(kernel::Boolean::cut, shape, step_text::moved(step_text::cylinder(5, 20), kernel::shifted({15, 20, -5}))));
    const auto turned = kernel::revolve_traced(
        {.outer = {kernel::Line{{0, 0}, {8, 0}}, kernel::Line{{8, 0}, {5, 12}}, kernel::Line{{5, 12}, {0, 12}}, kernel::Line{{0, 12}, {0, 0}}},
         .holes = {},
         .plane = {.origin = {42, 20, 10}, .x_axis = {1, 0, 0}, .normal = {0, -1, 0}}},
        {.origin = {42, 20, 10}, .direction = {0, 0, 1}}, TURN);
    if (!turned)
        throw std::runtime_error(turned.failure().reason);
    shape = made(kernel::combine(kernel::Boolean::join, shape, turned->shape));
    const auto edges = kernel::measure(shape)->edges;
    for (std::uint32_t edge = 1; edge <= static_cast<std::uint32_t>(edges); ++edge)
        if (const auto length = kernel::edge_length(shape, edge); length && std::abs(*length - 10) < 1e-6)
            if (const auto round = kernel::round_sized(shape, {{.edge = edge, .size = 3}}))
                return round->shape;
    throw std::runtime_error("no upright edge");
}

class StepExport : public testing::Test {
  protected:
    void run(const std::string &command) {
        ASSERT_EQ(hc_execute(context_.get(), command.c_str(), nullptr), HC_OK) << hc_last_error();
        ASSERT_EQ(hc_wait_rebuild(context_.get(), 60000), HC_OK) << hc_last_error();
    }
    void take(const std::string &bodies) {
        hc_export *taken = nullptr;
        ASSERT_EQ(hc_take_export(context_.get(), (R"({"bodies":)" + bodies + R"(,"quality":"draft"})").c_str(), &taken), HC_OK) << hc_last_error();
        export_.reset(taken);
        const char *report = nullptr;
        ASSERT_EQ(hc_make_export(taken, nullptr, nullptr, &report), HC_OK) << hc_last_error();
    }
    std::string options(const std::string &format, const std::string &more = R"("onePerBody":false,"existing":"replace")") const {
        return R"({"project":"assy","format":")" + format + R"(","folder":)" + json::write(json::Value{disk::utf8(folder_.folder())}) +
               R"(,"units":"in","encoding":"binary",)" + more + "}";
    }
    json::Array write(const std::string &options) {
        const char *planned = nullptr;
        EXPECT_EQ(hc_plan_export(export_.get(), options.c_str(), &planned), HC_OK) << hc_last_error();
        const auto before = json::parse(planned ? planned : "{}").value_or(json::Value{});
        const char *files = nullptr;
        EXPECT_EQ(hc_write_export(export_.get(), options.c_str(), nullptr, nullptr, &files), HC_OK) << hc_last_error();
        const auto value = json::parse(files ? files : "{}").value_or(json::Value{});
        EXPECT_EQ(schema::check(value, *schema::definition("export_files")).value_or(""), "");
        const auto *list = value.member("files");
        EXPECT_EQ(before.member("files")->as<json::Array>()->size(), list->as<json::Array>()->size());
        return *list->as<json::Array>();
    }
    kernel::StepFile read(const std::string &name) {
        const auto file = kernel::read_step(bytes_of(folder_.path(name)));
        if (!file)
            throw std::runtime_error(file.failure().reason);
        return *file;
    }

    std::unique_ptr<hc_context, decltype(&hc_destroy)> context_{hc_create(), &hc_destroy};
    std::unique_ptr<hc_export, decltype(&hc_free_export)> export_{nullptr, &hc_free_export};
    Temporary folder_;
};

} // namespace

// TC-1: a part that is there twice goes out in both forms and comes back the same.
TEST_F(StepExport, there_and_back) {
    const auto shape = bracket();
    const auto before = *kernel::measure(shape);
    const auto left = kernel::Motion{}, right = kernel::shifted({100, 20, 5});
    const std::vector<kernel::StepOut> both{
        {.part = "Bracket", .name = "Left", .colour = "#1f6fd6", .shape = shape, .source = "a", .at = left},
        {.part = "Bracket", .name = "Right", .colour = "#1f6fd6", .shape = step_text::moved(shape, right), .source = "a", .at = right}};
    run(imports::command("assy.step", step_text::written(both, kernel::StepForm::ap242, "Assy"), "part"));
    take(R"(["import-1","import-2"])");
    for (const std::string form : {"ap242", "ap214"}) {
        const auto files = write(options(form));
        ASSERT_EQ(files.size(), 1u);
        EXPECT_EQ(*files[0].member("name")->as<std::string>(), "assy.step");
        EXPECT_EQ(*files[0].member("faces")->as<double>(), 2 * before.faces);
        EXPECT_EQ(files[0].member("size"), nullptr) << "known only when it is written";
        const auto text = bytes_of(folder_.path("assy.step"));
        EXPECT_NE(text.find(form == "ap242" ? "AP242" : "AUTOMOTIVE_DESIGN"), std::string::npos);
        EXPECT_NE(text.find("SI_UNIT(.MILLI.,.METRE.)"), std::string::npos) << "millimetres, whatever the units say";
        write(options(form));
        EXPECT_EQ(bytes_of(folder_.path("assy.step")), text) << "the same input gives the same bytes";

        const auto back = read("assy.step");
        ASSERT_EQ(back.bodies.size(), 1u) << "the part is written once";
        EXPECT_EQ(back.products.at(back.bodies[0].product), "Bracket");
        const auto after = *kernel::measure(back.bodies[0].shape);
        EXPECT_NEAR(after.volume, before.volume, before.volume * 1e-5);
        EXPECT_EQ(after.faces, before.faces);
        std::size_t holes = 0;
        for (std::uint32_t face = 1; face <= back.bodies[0].faces; ++face)
            if (const auto size = kernel::size_of(back.bodies[0].shape, kernel::Part::face, face);
                size && size->form == kernel::Form::cylinder && size->radius && std::abs(*size->radius - 5) < 1e-9)
                ++holes;
        EXPECT_EQ(holes, 1u);
        ASSERT_EQ(back.places.size(), 2u);
        EXPECT_EQ(back.places[0].name, "Left");
        EXPECT_EQ(back.places[1].name, "Right");
        EXPECT_NEAR(back.places[1].at.shift.x - back.places[0].at.shift.x, 100, 1e-9);
        EXPECT_NEAR(back.places[1].at.shift.y - back.places[0].at.shift.y, 20, 1e-9);
        EXPECT_NEAR(back.places[1].at.shift.z - back.places[0].at.shift.z, 5, 1e-9);
        EXPECT_EQ(back.bodies[0].colour, "#1f6fd6");
    }
}

// TC-2: the reference is not in the file, and the threads that are only shown are counted.
TEST_F(StepExport, what_is_left_out) {
    run(commands::part("Plate"));
    run(commands::extrude("part-1", 80, 40, 20));
    run(commands::make("add_hole", R"({"part":"part-1","kind":"tapped","size":"M6","through":true,"positions":[{"x":20,"y":20},{"x":60,"y":20}],)"
                                   R"("face":{"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"}})"));
    run(imports::command("cube.stl", mesh_text::binary_stl(10), "reference"));
    run(imports::command("block.step", step_text::written({step_text::alone(step_text::cylinder(4, 9))}), "reference"));
    take(R"(["extrude-1","import-1","import-2"])");
    const auto files = write(options("ap242"));
    ASSERT_EQ(files.size(), 1u);
    EXPECT_EQ(files[0].member("bodies")->as<json::Array>()->size(), 1u);
    EXPECT_EQ(*files[0].member("plainThreads")->as<double>(), 2);
    const auto back = read("assy.step");
    ASSERT_EQ(back.bodies.size(), 1u);
    EXPECT_EQ(back.products.at(0), "Plate");
    EXPECT_EQ(kernel::measure(back.bodies[0].shape)->solids, 1);
    EXPECT_EQ(back.bodies[0].faces, 8u) << "six sides and two plain holes";
}

// C1, C7 of R-XCH-003: one file each when wanted, all or none.
TEST_F(StepExport, files_of_their_own_and_a_stop) {
    for (const char *name : {"Front", "Back"})
        run(commands::part(name));
    run(commands::extrude("part-1", 20, 20, 20));
    run(commands::extrude("part-2", 10, 10, 10));
    take(R"(["extrude-1","extrude-2"])");
    const auto own = options("ap242", R"("onePerBody":true,"existing":"ask")");
    const char *files = nullptr;
    for (const int after : {0, 3, 8, 30}) {
        int left = after;
        const auto stop = [](void *user, std::size_t, double) { return --*static_cast<int *>(user) < 0 ? 1 : 0; };
        const auto end = hc_write_export(export_.get(), own.c_str(), stop, &left, &files);
        if (end == HC_OK) // so quick that nothing asked again
            break;
        EXPECT_EQ(end, HC_STOPPED);
        EXPECT_TRUE(folder_.names().empty()) << after;
    }
    write(options("ap242", R"("onePerBody":true,"existing":"replace")"));
    auto names = folder_.names();
    std::sort(names.begin(), names.end());
    EXPECT_EQ(names, (std::vector<std::string>{"assy-Back.step", "assy-Front.step"}));
    EXPECT_EQ(read("assy-Back.step").products.at(0), "Back");
    EXPECT_EQ(hc_write_export(export_.get(), own.c_str(), nullptr, nullptr, &files), HC_BAD_FILE);
}
