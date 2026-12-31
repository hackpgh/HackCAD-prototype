// The build order and the exploded view of placed parts (R-ASM-008).
#include "core/assembly/build_order.h"
#include "core/bodies.h"
#include "core/model.h"

#include "mate_work.h"

#include <array>
#include <string>
#include <vector>

namespace {

using namespace mate_work;
using assembly_work::names;
using assembly_work::text_of;

std::array<double, 3> three(const json::Value &step, const char *name) {
    const auto &list = *step.member(name)->as<json::Array>();
    return {*list[0].as<double>(), *list[1].as<double>(), *list[2].as<double>()};
}

json::Value order(const Bench &bench, const std::string &open = "[]") { return assembly_work::look(bench, "build_order", *json::parse(R"({"of":"assembly","open":)" + open + "}")); }
json::Array steps(const Bench &bench, const std::string &open = "[]") { return *order(bench, open).member("steps")->as<json::Array>(); }

/** Whether the boxes of two steps share anything when each part lies at its offset. The boxes are those of the leaves in each step. */
bool overlap_apart(const Bench &bench, const json::Array &steps) {
    struct There {
        std::string step;
        kernel::Vec3 low, high;
    };
    std::vector<There> all;
    const auto model = bench.model();
    for (const auto &leaf : assembly::leaves(model)) {
        const auto plan = eval::plan_of(model);
        for (const auto &step : steps) {
            if (!assembly::is_in(leaf.path, text_of(step, "body")))
                continue;
            const auto by = three(step, "offset");
            for (const auto *body : assembly::bodies_of(plan, leaf.instance->source)) {
                const auto shape = core::shape(model, body->id);
                const auto box = kernel::bounding_box(kernel::placed(**shape, leaf.at)->shape);
                all.push_back({text_of(step, "body"), {box->low.x + by[0], box->low.y + by[1], box->low.z + by[2]}, {box->high.x + by[0], box->high.y + by[1], box->high.z + by[2]}});
            }
        }
    }
    for (const auto &a : all)
        for (const auto &b : all)
            if (a.step < b.step && std::min(a.high.x, b.high.x) - std::max(a.low.x, b.low.x) > 1e-6 && std::min(a.high.y, b.high.y) - std::max(a.low.y, b.low.y) > 1e-6 &&
                std::min(a.high.z, b.high.z) - std::max(a.low.z, b.low.z) > 1e-6)
                return true;
    return false;
}

/** Two sides and a back that are joined, and a drawer of a tray and a front on a slider. */
struct Cabinet : Bench {
    std::string left, right, back, tray, front, drawer;
    Cabinet() {
        const auto side = box("Side", 18, 300, 400), panel = box("Back", 264, 18, 400), bottom = box("Tray", 260, 270, 80), face = box("Front", 260, 18, 90);
        left = place(side);
        right = place(side, shifted(282, 0, 0));
        back = place(panel, shifted(18, 282, 0));
        join("fastened", this->side(left, "line-2"), this->side(back, "line-4"));
        join("fastened", this->side(back, "line-2"), this->side(right, "line-4"));
        tray = place(bottom, shifted(20, 10, 100));
        front = place(face, shifted(20, -8, 100));
        join("fastened", this->side(tray, "line-1"), this->side(front, "line-3"));
        act("create_assembly", R"({"name":"Drawer","instances":[)" + in_quotes(tray) + "," + in_quotes(front) + "]}");
        drawer = model().instances.back()->id;
        for (const auto &one : model().instances)
            if (one->kind == "assembly")
                drawer = one->id;
        join("slider", this->edge(left, "line-2", "start"), whole(drawer));
    }
};

} // namespace

// R-ASM-008 TC-1 (C1, C4, C5): nine placed parts lie apart at the full explosion, and nothing in the project changes.
TEST(placed_order, no_two_of_nine_overlap_when_apart) {
    Bench bench;
    const auto shell = bench.box("Shell", 124, 78, 8), pin = bench.box("Small", 20, 20, 10);
    const auto bottom = bench.place(shell), top = bench.place(shell, shifted(0, 0, 18));
    bench.join("fastened", bench.side(bottom, "end"), bench.side(top, "start"));
    for (int i = 0; i < 7; ++i)
        bench.place(pin, i == 6 ? shifted(5, 40, 8) : shifted(1 + 20.0 * i, 10, 8));
    const auto before = json::write(core::to_json(bench.model()));
    const auto all = steps(bench);
    ASSERT_EQ(all.size(), 9U);
    EXPECT_FALSE(overlap_apart(bench, all));
    EXPECT_EQ(json::write(core::to_json(bench.model())), before);
    EXPECT_EQ(three(all[0], "offset"), (std::array<double, 3>{0, 0, 0})) << "the first part stays";
    EXPECT_EQ(text_of(all[1], "body"), top);
    EXPECT_EQ(three(all[1], "way"), (std::array<double, 3>{0, 0, 1})) << "off the face it lies on";
}

// R-ASM-008 TC-2 (C1, C7): the drawer is one step until it is opened, and comes out along its slide.
TEST(placed_order, a_sub_assembly_is_one_step_until_it_is_opened) {
    Cabinet cabinet;
    auto all = steps(cabinet);
    ASSERT_EQ(names(all), (std::vector<std::string>{"Side", "Back", "Side 2", "Drawer"}));
    EXPECT_FALSE(overlap_apart(cabinet, all));
    EXPECT_EQ(three(all[3], "way"), (std::array<double, 3>{0, -1, 0})) << "the back is behind it";
    EXPECT_EQ(all[3].member("warning"), nullptr);
    all = steps(cabinet, "[" + in_quotes(cabinet.drawer) + "]");
    ASSERT_EQ(all.size(), 5U);
    EXPECT_EQ(text_of(all[3], "body"), cabinet.drawer + "/" + cabinet.tray);
    EXPECT_EQ(names(all)[4], "Front");
    EXPECT_FALSE(overlap_apart(cabinet, all));
}

// R-ASM-008 C3: the order of the assembly is kept apart from that of the parts in Model.
TEST(placed_order, a_member_changes_the_order) {
    Cabinet cabinet;
    const auto body = cabinet.model().parts.front()->features.front()->id;
    cabinet.act("set_build_order", R"({"bodies":[)" + in_quotes(body) + "]}");
    EXPECT_FALSE(*order(cabinet).member("changed")->as<bool>());
    cabinet.act("set_build_order", R"({"bodies":[)" + in_quotes(cabinet.drawer) + "," + in_quotes(cabinet.back) + "]}");
    EXPECT_TRUE(*order(cabinet).member("changed")->as<bool>());
    EXPECT_EQ(names(steps(cabinet)), (std::vector<std::string>{"Drawer", "Back", "Side", "Side 2"}));
    EXPECT_EQ(names(steps(cabinet, "[" + in_quotes(cabinet.drawer) + "]"))[1], "Front") << "its parts stand where it does";
    EXPECT_TRUE(*assembly_work::look(cabinet, "build_order").member("changed")->as<bool>()) << "that of Model is still there";
    EXPECT_NE(cabinet.refused("set_build_order", R"({"bodies":[)" + in_quotes(body) + "," + in_quotes(cabinet.drawer) + "]}"), "ok");
    EXPECT_NE(cabinet.refused("set_build_order", R"({"bodies":["inst-99"]})"), "ok");
    cabinet.act("set_build_order", R"({"bodies":[],"of":"assembly"})");
    EXPECT_FALSE(*order(cabinet).member("changed")->as<bool>());
    EXPECT_TRUE(*assembly_work::look(cabinet, "build_order").member("changed")->as<bool>());
}

// R-ASM-008 C1: what is hidden or only a reference is no step.
TEST(placed_order, references_and_hidden_parts_are_no_steps) {
    Bench bench;
    const auto part = bench.box("Block", 20, 20, 20);
    bench.place(part);
    const auto hidden = bench.place(part, shifted(30, 0, 0));
    bench.act("insert_instance", R"({"part":)" + in_quotes(part) + R"(,"mode":"reference"})");
    bench.act("set_instance", R"({"instance":)" + in_quotes(hidden) + R"(,"hidden":true})");
    EXPECT_EQ(steps(bench).size(), 1U);
}
