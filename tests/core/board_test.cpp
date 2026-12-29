// A board that is drawn in HackCAD and milled (R-ELEC-008 to R-ELEC-011): its outline, the parts on it, the rules of the bit, traces
// and the design check, and its 3D body.
#include "core/electronics/board.h"
#include "core/electronics/board_check.h"
#include "core/electronics/board_form.h"
#include "core/electronics/board_shape.h"
#include "core/electronics/boards.h"
#include "core/electronics/rules.h"
#include "core/files.h"
#include "core/library/part.h"
#include "core/modules.h"
#include "core/schema.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "library/insert_work.h"
#include "marked_plate.h"
#include "night_light.h"

namespace {

using commands::make;
using core::electronics::Layout;
using json::Value;

double number(const Value &value, const char *name) { return *value.member(name)->as<double>(); }
std::string text(const Value &value, const char *name) { return *value.member(name)->as<std::string>(); }
json::Array list(const Value &value, const char *name) { return *value.member(name)->as<json::Array>(); }

// A project with a milled board on its only layout, layout-1; its solid is board-1.
struct Drawn : insert_work::Work {
    explicit Drawn(const std::string &more = R"("width":80,"height":60)") { good(make("add_layout", R"({"type":"milled",)" + more + "}")); }

    std::string on(const std::string &type, const std::string &more) { return run(make(type, R"({"layout":"layout-1",)" + more + "}")); }
    void put(const std::string &type, const std::string &more) { EXPECT_EQ(on(type, more), "ok") << type << " " << more; }

    // Puts a new part of the library, or one of the circuit, on the board.
    void part(const std::string &named, double x, double y, const std::string &more = "") {
        const bool listed = core::electronics::part_named(*model().netlist, named) != nullptr;
        put("place_on_board", R"(")" + std::string(listed ? "part" : "library") + R"(":")" + named + R"(","x":)" + std::to_string(x) + R"(,"y":)" + std::to_string(y) +
                                  (more.empty() ? "" : "," + more));
    }
    const Layout &layout() const { return *model().layouts.front(); }
    // What a view of the board answers, which must fit the schema.
    Value view(const std::string &name, const std::string &more = "") const {
        const auto args = *json::parse(R"({"layout":"layout-1")" + (more.empty() ? "" : "," + more) + "}");
        for (const auto &one : core::electronics::board_apart_views())
            if (one.name == name) {
                EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "") << more;
                auto answer = one.read(model(), args, {});
                EXPECT_EQ(schema::check(answer, *schema::definition("view:" + name)).value_or(""), "") << json::write(answer);
                return answer;
            }
        throw std::runtime_error("no view " + name);
    }
    // The kinds of the errors that the design check finds.
    std::vector<std::string> kinds() const {
        std::vector<std::string> result;
        for (const auto &one : list(view("board_check"), "errors"))
            result.push_back(text(one, "kind"));
        return result;
    }
    // A part as the view `board` has it.
    Value shown(const std::string &designator) const {
        for (const auto &one : list(view("board"), "parts"))
            if (text(one, "part") == designator)
                return one;
        throw std::runtime_error("no part " + designator);
    }
    // The model with a change that no command makes.
    template <typename Change> core::Model with(Change change) const {
        auto changed = model();
        auto layout = *changed.layouts.front();
        change(layout);
        changed.layouts.front() = std::make_shared<const Layout>(std::move(layout));
        return changed;
    }
};

// The middle of a pad: of the points of its core.
kernel::Point2 middle(const Value &pad) {
    kernel::Point2 sum{0, 0};
    const auto &points = *pad.member("copper")->member("points")->as<json::Array>();
    for (const auto &point : points) {
        sum.x += *(*point.as<json::Array>())[0].as<double>() / double(points.size());
        sum.y += *(*point.as<json::Array>())[1].as<double>() / double(points.size());
    }
    return sum;
}

kernel::Point2 pad_of(const Value &part, const std::string &pin) {
    for (const auto &pad : list(part, "pads"))
        if (text(pad, "pin") == pin)
            return middle(pad);
    throw std::runtime_error("no pad " + pin);
}

std::string points(const std::vector<kernel::Point2> &all) {
    std::string result;
    for (const auto &one : all)
        result += (result.empty() ? "[" : ",[") + std::to_string(one.x) + "," + std::to_string(one.y) + "]";
    return R"("points":[)" + result + "]";
}

std::vector<core::electronics::Finding> errors_of(const core::Model &model) {
    const auto checked = core::electronics::check_board(model, *model.layouts.front());
    if (const auto *refused = std::get_if<core::Refusal>(&checked))
        throw std::runtime_error(refused->reason);
    return std::get<core::electronics::Checked>(checked).errors;
}

// The night light on a board of 70 x 50, every part on top and none over the edge.
struct NightLight : Drawn {
    NightLight() : Drawn(R"("width":70,"height":50)") {
        for (const auto &command : night_light::circuit())
            good(command);
        part("U1", 0, 12, R"("rotation":90)");
        part("R1", -25, -8);
        part("R2", -10, -8);
        part("D1", 5, -8);
        part("S1", 18, -10);
        part("LDR1", -20, -18);
    }
};

} // namespace

// R-ELEC-008 TC-1
TEST(board, outline_layers_and_vias) {
    Drawn work(R"("width":220,"height":88,"corner":22,"copper":2)");
    const auto shape = core::electronics::shape_of(work.model(), work.layout());
    ASSERT_TRUE(std::holds_alternative<core::electronics::BoardShape>(shape));
    EXPECT_NEAR(core::electronics::area_of(std::get<core::electronics::BoardShape>(shape)), 18944.5, 0.1);
    EXPECT_EQ(work.layout().board.thickness, 1.6);
    EXPECT_EQ(work.on("set_board", R"("corner":45)").rfind("outline_not_valid", 0), 0U);
    EXPECT_EQ(work.on("set_board", R"("copper":3)"), "A board that you mill has 1 or 2 copper layers, not 3.");

    // A sketch whose outline has a gap of 0.1 mm, and one that is closed.
    work.good(commands::part("Outline"));
    const auto line = [](int number, double x1, double y1, double x2, double y2) {
        const auto point = [](double x, double y) { return "[" + std::to_string(x) + "," + std::to_string(y) + "]"; };
        return R"({"id":"line-)" + std::to_string(number) + R"(","kind":"line","start":)" + point(x1, y1) + R"(,"end":)" + point(x2, y2) + "}";
    };
    const auto outline = [&](double gap) {
        return make("add_sketch", R"({"part":"part-2","constraints":[],"entities":[)" + line(1, 10, 10, 50, 10) + "," + line(2, 50, 10, 50, 40) + "," + line(3, 50, 40, 10, 40) + "," +
                                      line(4, 10, 40, 10, 10 + gap) + "]}");
    };
    work.good(outline(0.1));
    work.good(outline(0));
    EXPECT_EQ(work.on("set_board", R"("sketch":"sketch-1")").rfind("outline_not_valid", 0), 0U);
    work.put("set_board", R"("sketch":"sketch-2")");
    EXPECT_NEAR(work.layout().width, 40, 1e-6);
    EXPECT_NEAR(work.layout().height, 30, 1e-6);
    EXPECT_NEAR(work.measures("board-1").volume, 40 * 30 * 1.6, 0.01);

    // A via needs two sides, and joins them (R-ELEC-010 C3).
    Drawn both;
    both.part("resistor", 0, 15);
    both.part("resistor", 0, -15);
    both.good(make("connect_pins", R"({"from":"R1.1","to":"R2.1"})"));
    const auto from = pad_of(both.shown("R1"), "1"), to = pad_of(both.shown("R2"), "1");
    EXPECT_EQ(number(both.view("board"), "open"), 1);
    both.put("add_via", R"("net":"net-1","x":-20,"y":0)");
    both.put("add_trace", R"("layer":"top",)" + points({from, {-20, 0}}));
    EXPECT_EQ(number(both.view("board"), "open"), 1);
    both.put("add_trace", R"("layer":"bottom",)" + points({{-20, 0}, to}));
    EXPECT_EQ(number(both.view("board"), "open"), 0);
    EXPECT_NE(both.on("set_board", R"("copper":1)").find("vias"), std::string::npos);

    Drawn one(R"("width":80,"height":60,"copper":1)");
    one.part("resistor", 0, 0);
    one.good(make("connect_pins", R"({"from":"R1.1","to":"R1.2"})"));
    EXPECT_NE(one.on("add_via", R"("net":"net-1","x":0,"y":10)").find("2 copper layers"), std::string::npos);
    EXPECT_NE(one.on("add_trace", R"("layer":"top",)" + points({{0, 0}, {5, 5}})).find("bottom"), std::string::npos);
}

// R-ELEC-008 TC-2
TEST(board, parts_sit_where_they_are_put) {
    Drawn work(R"("width":220,"height":88,"corner":22)");
    work.part("arduino-nano", -92, 22);
    const auto read = core::read(core::write(work.model()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    const auto &again = std::get<core::Model>(read).layouts.front()->placements.front();
    EXPECT_NEAR(again.spot->at.x, -92, 0.0005);
    EXPECT_NEAR(again.spot->at.y, 22, 0.0005);
    EXPECT_EQ(core::write(std::get<core::Model>(read)), core::write(work.model()));

    // On the bottom the footprint is mirrored left to right.
    work.part("resistor", 10, 0, R"("side":"bottom")");
    const auto pads = work.shown("R1");
    EXPECT_NEAR(pad_of(pads, "1").x, 15.08, 1e-6);
    EXPECT_NEAR(pad_of(pads, "2").x, 4.92, 1e-6);
    work.part("usb-c-power", 40, 0, R"("side":"bottom")");
    std::size_t surface = 0;
    for (const auto &pad : list(work.shown("J1"), "pads"))
        if (!pad.member("hole")->as<json::Object>()) {
            ++surface;
            EXPECT_FALSE(*pad.member("top")->as<bool>());
            EXPECT_TRUE(*pad.member("bottom")->as<bool>());
        }
    EXPECT_GT(surface, 0U);
}

TEST(board, a_connector_dropped_by_the_edge_turns_outward) {
    Drawn work;
    work.part("usb-c-power", 0, -28, R"("drop":true)");
    const auto &spot = work.layout().placements.front();
    const auto placed = core::electronics::placed_parts(work.model(), work.layout()).front();
    ASSERT_FALSE(placed.ports.empty());
    EXPECT_NEAR(placed.ports.front().out.x, 0, 1e-6);
    EXPECT_NEAR(placed.ports.front().out.y, -1, 1e-6);
    EXPECT_NEAR(placed.ports.front().at.y, -30, 1e-6);
    EXPECT_NE(spot.spot->at.y, -28);

    work.part("usb-c-power", 10, -25, R"("drop":true)");
    EXPECT_EQ(work.layout().placements.back().spot->at.y, -25);
    EXPECT_EQ(work.layout().placements.back().rotation, 0);
}

TEST(board, copper_in_a_keep_out_area_is_reported) {
    Drawn work;
    work.part("resistor", 0, 0);
    work.good(make("connect_pins", R"({"from":"R1.1","to":"R1.2"})"));
    work.put("add_trace", points({{-5.08, 0}, {-5.08, 12}, {5.08, 12}, {5.08, 0}}));
    EXPECT_TRUE(work.kinds().empty());
    work.put("add_keep_out", points({{-2, 8}, {2, 8}, {2, 16}, {-2, 16}}));
    EXPECT_EQ(work.kinds(), std::vector<std::string>{"keep_out"});
}

// R-ELEC-009 TC-1
TEST(board_rules, come_from_the_bit) {
    using core::electronics::Bit;
    const auto rules = [](Bit bit) {
        core::electronics::Board board;
        board.bit = bit;
        return core::electronics::rules_of(board);
    };
    const auto fine = rules({.pointed = true, .angle = 30, .tip = 0.1, .depth = 0.1});
    EXPECT_NEAR(fine.cut, 0.1536, 0.0001);
    EXPECT_NEAR(fine.least_clearance, 0.4, 1e-9);
    EXPECT_NEAR(fine.least_width, 0.4, 1e-9);
    EXPECT_NEAR(fine.width, 0.6, 1e-9);
    const auto wide = rules({.pointed = true, .angle = 60, .tip = 0.2, .depth = 0.15});
    EXPECT_NEAR(wide.cut, 0.3732, 0.0001);
    EXPECT_NEAR(wide.least_clearance, 0.75, 1e-9);
    EXPECT_NEAR(wide.least_width, 0.75, 1e-9);
    EXPECT_NEAR(wide.width, 0.75, 1e-9);
    EXPECT_NEAR(rules({.pointed = false, .diameter = 1.5875, .depth = 0.1}).least_clearance, 3.2, 1e-9);
}

// R-ELEC-009 TC-2
TEST(board_rules, change_with_the_bit_and_leave_the_traces) {
    Drawn work;
    auto rules = *work.view("board").member("rules");
    EXPECT_NEAR(number(rules, "width"), 0.6, 1e-9);
    EXPECT_NEAR(number(rules, "clearance"), 0.4, 1e-9);
    EXPECT_FALSE(*rules.member("checked")->as<bool>());

    work.put("set_board_rules", R"("bit":{"kind":"v","angle":30,"tip":0.1,"depth":0.1})");
    work.part("resistor", 0, 0);
    work.good(make("connect_pins", R"({"from":"R1.1","to":"R1.2"})"));
    work.put("add_trace", points({{-5.08, 0}, {0, 10}}) + R"(,"via":true)");
    work.put("add_trace", points({{5.08, 0}, {0, 10}}));
    EXPECT_TRUE(work.kinds().empty());
    work.put("set_board_rules", R"("bit":{"kind":"v","angle":60,"tip":0.2,"depth":0.15})");
    EXPECT_EQ(work.kinds(), (std::vector<std::string>{"trace_width", "trace_width"}));
    for (const auto &trace : work.layout().board.traces)
        EXPECT_NEAR(trace.width, 0.6, 1e-9);

    work.put("set_board_rules", R"("bit":{"kind":"v","angle":30,"tip":0.1,"depth":0.1})");
    work.put("set_board_rules", R"("clearance":0.5)");
    const auto refused = work.on("set_board_rules", R"("clearance":0.3)");
    EXPECT_EQ(refused.rfind("below_bit_minimum", 0), 0U) << refused;
    EXPECT_NE(refused.find("0.4 mm"), std::string::npos) << refused;
    EXPECT_NEAR(number(*work.view("board").member("rules"), "clearance"), 0.5, 1e-9);
    EXPECT_EQ(work.on("add_trace", points({{-5.08, 0}, {5.08, 0}}) + R"(,"width":0.3)").rfind("below_bit_minimum", 0), 0U);

    // A typed value that the new bit cannot make gives way, and the bit is saved with the board (C4, C8).
    work.put("set_board_rules", R"("bit":{"kind":"v","angle":60,"tip":0.2,"depth":0.15})");
    EXPECT_NEAR(number(*work.view("board").member("rules"), "clearance"), 0.75, 1e-9);
    const auto read = core::read(core::write(work.model()));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read)) << std::get<core::Refusal>(read).reason;
    const auto &bit = std::get<core::Model>(read).layouts.front()->board.bit;
    ASSERT_TRUE(bit);
    EXPECT_TRUE(bit->pointed);
    EXPECT_EQ(bit->angle, 60);
    EXPECT_EQ(bit->tip, 0.2);
    EXPECT_EQ(bit->depth, 0.15);
}

// R-ELEC-010 TC-1
TEST(board_traces, join_the_pads_of_one_net) {
    NightLight work;
    const auto open = number(work.view("board"), "open");
    EXPECT_EQ(open, 10);
    const auto nano = work.shown("U1"), r1 = work.shown("R1");
    const auto d9 = pad_of(nano, "D9"), a0 = pad_of(nano, "A0"), r1_1 = pad_of(r1, "1");
    EXPECT_NE(work.on("add_trace", points({d9, {0, 0}})).find("free space"), std::string::npos);
    const auto other = work.on("add_trace", points({d9, a0}));
    EXPECT_NE(other.find("D9"), std::string::npos) << other;
    EXPECT_NE(other.find("A0"), std::string::npos) << other;
    work.put("add_trace", points({d9, {d9.x, -2}, r1_1}));
    EXPECT_EQ(number(work.view("board"), "open"), open - 1);
    EXPECT_TRUE(work.layout().board.traces.front().locked);
    work.put("lock_traces", R"("traces":["trace-1"],"locked":false)");
    EXPECT_FALSE(work.layout().board.traces.front().locked);
    work.put("delete_board_items", R"("items":["trace-1"])");
    EXPECT_EQ(number(work.view("board"), "open"), open);
}

// Finishing on a pin of no net asks first, and joins it when the member says so (A-ELEC-1 K2).
TEST(board_traces, join_a_pin_of_no_net_only_when_told) {
    Drawn work;
    work.part("resistor", 0, 10);
    work.part("resistor", 0, -10);
    const auto from = pad_of(work.shown("R1"), "1"), to = pad_of(work.shown("R2"), "1");
    EXPECT_EQ(text(work.view("trace_preview", R"("layer":"bottom",)" + points({from, to})), "finish"), "unconnected");
    EXPECT_NE(work.on("add_trace", points({from, to})).find("on no net"), std::string::npos);
    work.put("add_trace", points({from, to}) + R"(,"connect":true)");
    ASSERT_EQ(work.model().netlist->nets.size(), 1U);
    EXPECT_EQ(work.model().netlist->nets.front().pins, (std::vector<std::string>{"R1.1", "R2.1"}));
    EXPECT_EQ(text(work.view("trace_preview", R"("layer":"bottom",)" + points({from, {20, 20}})), "finish"), "free");
    EXPECT_EQ(text(work.view("trace_preview", R"("layer":"bottom",)" + points({from, to})), "finish"), "ok");
    EXPECT_EQ(text(work.view("trace_preview", R"("layer":"bottom",)" + points({{20, 20}, to})), "finish"), "no_start");
}

// R-ELEC-010 C8: a piece is dragged across itself, and the ends stay on their pads.
TEST(board_traces, a_dragged_piece_keeps_its_ends) {
    Drawn work;
    work.part("resistor", 0, 0);
    work.good(make("connect_pins", R"({"from":"R1.1","to":"R1.2"})"));
    work.put("add_trace", points({{-5.08, 0}, {5.08, 0}}));
    work.put("change_trace", R"("trace":"trace-1","segment":0,"by":{"x":3,"y":2})");
    const auto &moved = work.layout().board.traces.front().points;
    ASSERT_EQ(moved.size(), 4U);
    EXPECT_NEAR(moved[0].x, -5.08, 1e-9);
    EXPECT_NEAR(moved[1].x, -5.08, 1e-9);
    EXPECT_NEAR(moved[1].y, 2, 1e-9);
    EXPECT_NEAR(moved[2].y, 2, 1e-9);
    EXPECT_NEAR(moved[3].y, 0, 1e-9);
    EXPECT_NE(work.on("change_trace", R"("trace":"trace-1","points":[[-5.08,0],[5.08,7]])").find("free space"), std::string::npos);
    work.put("delete_board_items", R"("net":"net-1")");
    EXPECT_TRUE(work.layout().board.traces.empty());
}

// R-ELEC-010 TC-1 (C9): the trace of a part that moves stays, and its connection is open again.
TEST(board_traces, stay_when_their_part_moves) {
    Drawn work;
    work.part("resistor", 0, 0);
    work.good(make("connect_pins", R"({"from":"R1.1","to":"R1.2"})"));
    work.put("add_trace", points({{-5.08, 0}, {5.08, 0}}));
    EXPECT_EQ(number(work.view("board"), "open"), 0);
    work.part("R1", 0, 5);
    ASSERT_EQ(work.layout().board.traces.size(), 1U);
    EXPECT_EQ(points(work.layout().board.traces.front().points), points({{-5.08, 0}, {5.08, 0}}));
    EXPECT_EQ(number(work.view("board"), "open"), 1);
}

// R-ELEC-010 TC-2
TEST(board_check, two_traces_too_close) {
    NightLight work;
    const auto checked = errors_of(work.with([&](Layout &layout) {
        const auto lay = [&](const char *id, const char *net, double y) {
            layout.board.traces.push_back({.id = id, .net = net, .top = false, .width = 0.6, .points = {{-30, y}, {-15, y}}});
        };
        lay("trace-1", "net-5", -1);
        lay("trace-2", "net-2", -1.9);
    }));
    ASSERT_EQ(checked.size(), 1U);
    EXPECT_EQ(checked[0].kind, "clearance");
    EXPECT_EQ((std::set<std::string>(checked[0].nets.begin(), checked[0].nets.end())), (std::set<std::string>{"net-2", "net-5"}));
    EXPECT_NEAR(*checked[0].measured, 0.3, 0.001);
    EXPECT_NEAR(*checked[0].required, 0.4, 1e-9);
}

TEST(board_check, one_fault_gives_one_error) {
    Drawn work;
    work.part("resistor", 0, 0); // net-1 joins both of its pins
    work.good(make("connect_pins", R"({"from":"R1.1","to":"R1.2"})"));
    EXPECT_TRUE(work.kinds().empty());
    EXPECT_EQ(list(work.view("board_check"), "unrouted").size(), 1U);
    const auto kinds = [](const core::Model &model) {
        std::vector<std::string> result;
        for (const auto &one : errors_of(model))
            result.push_back(one.kind);
        return result;
    };
    const auto one = [](const char *kind) { return std::vector<std::string>{kind}; };
    EXPECT_EQ(kinds(work.with([](Layout &layout) {
        layout.board.traces.push_back({.id = "trace-1", .net = "net-1", .top = false, .width = 0.3, .points = {{-5.08, 0}, {5.08, 0}}});
    })), one("trace_width"));
    EXPECT_EQ(kinds(work.with([](Layout &layout) { layout.board.holes.push_back({.id = "drill-1", .at = {-38.7, 20}, .diameter = 1}); })), one("hole_to_edge"));
    EXPECT_EQ(kinds(work.with([](Layout &layout) {
        layout.board.holes.push_back({.id = "drill-1", .at = {20, 20}, .diameter = 1});
        layout.board.holes.push_back({.id = "drill-2", .at = {21.4, 20}, .diameter = 1});
    })), one("hole_to_hole"));

    EXPECT_EQ(kinds(work.with([](Layout &layout) {
        layout.board.traces.push_back({.id = "trace-1", .net = "net-1", .top = false, .width = 0.6, .points = {{-5.08, 0}, {5.08, 0}}});
        layout.board.holes.push_back({.id = "drill-1", .at = {0, 0}, .diameter = 1});
    })), one("hole_in_copper"));

    Drawn single(R"("width":80,"height":60,"copper":1)");
    single.part("usb-c-power", 0, 0);
    const auto found = single.kinds();
    EXPECT_GT(std::count(found.begin(), found.end(), "no_copper"), 0);

    Drawn outside;
    outside.part("led-red", 0, 29.8);
    EXPECT_EQ(outside.kinds(), one("beyond_outline"));
}

TEST(board_check, parts_on_top_of_each_other) {
    Drawn work;
    work.part("resistor", 0, 0);
    work.part("resistor", 0, 1.5, R"("rotation":90)");
    EXPECT_EQ(work.kinds(), std::vector<std::string>{"parts_overlap"});
    work.part("R2", 0, 1.5, R"("side":"bottom")");
    EXPECT_EQ(work.kinds(), std::vector<std::string>{});
}

// R-ELEC-011 TC-1
TEST(board_solid, plate_with_four_holes) {
    Drawn work(R"("width":70,"height":50)");
    std::vector<core::electronics::BoardHole> holes;
    for (const auto x : {-30, 30})
        for (const auto y : {-20, 20}) {
            work.put("add_board_hole", R"("x":)" + std::to_string(x) + R"(,"y":)" + std::to_string(y) + R"(,"diameter":3)");
            holes.push_back({.id = "drill-" + std::to_string(holes.size() + 1), .at = {double(x), double(y)}, .diameter = 3});
        }
    EXPECT_NEAR(work.measures("board-1").volume, 5554.8, 0.5);
    const auto drawn = core::electronics::form_of(work.model(), work.layout());
    const auto typed = core::electronics::typed_form(70, 50, 0, 1.6, holes); // a board that somebody has
    ASSERT_TRUE(std::holds_alternative<core::electronics::BoardForm>(drawn));
    ASSERT_TRUE(std::holds_alternative<core::electronics::BoardForm>(typed));
    EXPECT_EQ(core::electronics::solid_text(std::get<core::electronics::BoardForm>(drawn)), core::electronics::solid_text(std::get<core::electronics::BoardForm>(typed)));
}

TEST(board_solid, night_light_with_its_parts) {
    NightLight work;
    const auto form = core::electronics::form_of(work.model(), work.layout());
    ASSERT_TRUE(std::holds_alternative<core::electronics::BoardForm>(form));
    EXPECT_EQ(std::get<core::electronics::BoardForm>(form).holes.size(), 40U);
    EXPECT_EQ(std::get<core::electronics::BoardForm>(form).bodies.size(), 6U);
    std::size_t boards = 0, components = 0;
    for (const auto &part : work.model().parts)
        for (const auto &feature : part->features) {
            boards += feature->type == "board";
            components += feature->type == "board_component";
            EXPECT_GT(work.measures(feature->id).volume, 0) << feature->id;
        }
    EXPECT_EQ(boards, 1U);
    EXPECT_EQ(components, 6U);
    EXPECT_GE(work.measures("board_component-1").low.z, 1.6 - 5); // the pins of the Nano reach through the board
    EXPECT_EQ(work.body("board_component-1").name, "U1 Arduino Nano");
    const auto on_top = work.measures("board_component-4");
    work.part("D1", 5, -8, R"("side":"bottom")");
    const auto below = work.measures("board_component-4");
    EXPECT_NEAR(below.high.z, 1.6 - on_top.low.z, 1e-6);
    EXPECT_NEAR(below.low.z, 1.6 - on_top.high.z, 1e-6);
}

// R-ELEC-011 TC-2
TEST(board_solid, joints_and_sketches_stay_on_a_changed_board) {
    Drawn work(R"("width":70,"height":50)");
    work.put("add_board_hole", R"("x":-30,"y":0,"diameter":3)");
    work.put("add_board_hole", R"("x":30,"y":0,"diameter":3)");
    ASSERT_EQ(work.insert(insert_work::builtin("disc-magnet").text, R"("joint":{"body":"board-1","face":"board-1/board/end","hole":"board-1/drill-2/side"})"), "ok");
    work.good(make("add_sketch", R"({"part":"part-1","entities":[],"constraints":[],"attachment":{"face":{"feature":"board-1","path":"board-1/board/end"}}})"));
    const auto middle = [&] {
        const auto size = work.measures("library_part-1");
        return (size.low.x + size.high.x) / 2;
    };
    EXPECT_NEAR(middle(), 30, 1e-6);
    work.put("set_board", R"("width":80)");
    work.put("change_board_hole", R"("hole":"drill-2","x":35)");
    EXPECT_NEAR(middle(), 35, 1e-6);
    const auto lies = core::attach::resolve(work.model(), core::attach::feature_of(work.model(), "sketch-1")->params.at("attachment"));
    EXPECT_TRUE(std::holds_alternative<kernel::FlatFace>(lies)) << std::get<std::string>(lies);
}

// R-MACH-006 C1, C3: a board is a part, so its faces and those of what stands on it take the mark and keep it.
TEST(board_solid, machined_faces_stay_on_a_changed_board) {
    using Marks = std::vector<std::string>;
    Drawn work(R"("width":70,"height":50)");
    work.put("add_board_hole", R"("x":-30,"y":0,"diameter":3)");
    work.put("add_board_hole", R"("x":30,"y":0,"diameter":3)");
    work.part("raspberry-pi-pico", 0, 0);
    const auto top = marked::face(work.model(), kernel::Form::flat, {0, 0, 1.6}, 0, "board-1");
    const auto hole = marked::face(work.model(), kernel::Form::cylinder, {}, 1.5, "board-1");
    const auto component = marked::face(work.model(), kernel::Form::flat, {0, 0, 2.6}, 0, "board_component-1");
    work.good(marked::mark({top, hole, component}));
    EXPECT_EQ(marked::machined(work.model()), Marks(3, "Ra 3.2 ok 1"));
    work.put("set_board", R"("width":80)");
    work.put("change_board_hole", R"("hole":"drill-1","x":-35)");
    work.part("U1", 5, 5);
    EXPECT_EQ(marked::machined(work.model()), Marks(3, "Ra 3.2 ok 1"));
    work.put("delete_board_items", R"("items":["drill-1","drill-2"])");
    EXPECT_EQ(marked::machined(work.model()), (Marks{"Ra 3.2 ok 1", "Ra 3.2 lost 0", "Ra 3.2 ok 1"}));
}

// R-ELEC-011 C4: a part whose height nobody knows is 1 mm high until one is typed.
TEST(board_solid, a_part_without_a_height_is_flat) {
    Drawn work;
    work.part("raspberry-pi-pico", 0, 0);
    EXPECT_TRUE(std::holds_alternative<std::monostate>(work.shown("U1").member("height")->content));
    EXPECT_NEAR(work.measures("board_component-1").high.z, 2.6, 1e-6);
    work.part("U1", 0, 0, R"("height":8)");
    EXPECT_NEAR(work.measures("board_component-1").high.z, 9.6, 1e-6);
}

// Deleting in the tree and in the circuit keep the drawing and the 3D bodies together.
TEST(board, what_is_deleted_goes_everywhere) {
    NightLight work;
    work.good(make("delete_feature", R"({"feature":"board_component-2"})")); // R1
    EXPECT_EQ(work.layout().placements.size(), 5U);
    EXPECT_TRUE(core::electronics::part_named(*work.model().netlist, "R1"));
    work.good(make("delete_electronic_part", R"({"part":"R2"})"));
    EXPECT_EQ(work.layout().placements.size(), 4U);
    EXPECT_EQ(core::attach::feature_of(work.model(), "board_component-3"), nullptr);
    work.good(make("delete_feature", R"({"feature":"board-1"})"));
    EXPECT_TRUE(work.model().layouts.empty());
    EXPECT_TRUE(work.model().netlist);
    EXPECT_TRUE(work.document.undo());
    EXPECT_EQ(work.layout().placements.size(), 4U);
}

// R-ELEC-008 C10: a part near the middle of another one snaps to it, with a guide.
TEST(board, a_dragged_part_lines_up_with_others) {
    Drawn work;
    work.part("tactile-button", 20, 10);
    work.part("tactile-button", -20, -10);
    const auto near_it = work.view("spot_preview", R"("part":"S2","x":-20,"y":9.7)");
    EXPECT_EQ(number(near_it, "y"), 10);
    ASSERT_EQ(list(near_it, "guides").size(), 1U);
    EXPECT_EQ(text(list(near_it, "guides")[0], "part"), "S1");
    EXPECT_TRUE(list(work.view("spot_preview", R"("part":"S2","x":-20,"y":9.4)"), "guides").empty());
    EXPECT_FALSE(list(work.view("spot_preview", R"("part":"S2","x":20,"y":12)"), "faults").empty());
}
