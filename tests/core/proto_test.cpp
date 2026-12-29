// Proto boards (R-ELEC-003, R-ELEC-004, R-ELEC-005): the holes of each type and what joins them, parts in the holes with the reason
// when they cannot go there, and the holes that are joined to one.
#include "core/electronics/boards.h"
#include "core/electronics/holes.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/files.h"
#include "core/json.h"
#include "core/library/build.h"
#include "core/library/part.h"
#include "core/model.h"
#include "core/schema.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "command_work.h"
#include "commands.h"
#include "library/insert_work.h"
#include "night_light.h"

namespace {

using commands::make;
using core::electronics::Holes;
using core::electronics::Layout;
using json::Value;

double number(const Value &value, const char *name) { return *value.member(name)->as<double>(); }
std::string text(const Value &value, const char *name) { return *value.member(name)->as<std::string>(); }
json::Array list(const Value &value, const char *name) {
    const auto *found = value.member(name);
    return found ? *found->as<json::Array>() : json::Array{};
}

Layout board(const std::string &type, int columns = 0, int rows = 0) {
    Layout layout;
    layout.type = type;
    const auto fixed = core::electronics::fixed_size(type);
    layout.columns = fixed ? fixed->first : columns;
    layout.rows = fixed ? fixed->second : rows;
    return layout;
}

// A project whose layouts are proto boards; `view` answers for the first one unless told otherwise.
struct Proto : insert_work::Work {
    std::string add(const std::string &type, const std::string &more = "") {
        return run(make("add_layout", R"({"type":")" + type + "\"" + (more.empty() ? "" : "," + more) + "}"));
    }
    std::string place(const std::string &what, const std::string &more) {
        const bool listed = model().netlist && core::electronics::part_named(*model().netlist, what);
        return run(make("place_in_holes", R"({"layout":"layout-1",")" + std::string(listed ? "part" : "library") + R"(":")" + what + "\"," + more + "}"));
    }
    void put(const std::string &what, const std::string &more) { EXPECT_EQ(place(what, more), "ok") << what << " " << more; }
    void circuit() {
        for (const auto &command : night_light::circuit())
            good(command);
    }
    const Layout &layout(std::size_t at = 0) const { return *model().layouts.at(at); }
    std::string file() const { return json::write(core::to_json(model())); }

    static Value answer(const core::Model &model, const std::string &name, const std::string &more = "") {
        const auto args = *json::parse(R"({"layout":"layout-1")" + (more.empty() ? "" : "," + more) + "}");
        for (const auto &one : core::electronics::proto_apart_views())
            if (one.name == name) {
                EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "") << more;
                auto result = one.read(model, args, {});
                EXPECT_EQ(schema::check(result, *schema::definition("view:" + name)).value_or(""), "") << json::write(result).substr(0, 2000);
                return result;
            }
        throw std::runtime_error("no view " + name);
    }
    Value view(const std::string &name, const std::string &more = "") const { return answer(model(), name, more); }

    // The model with something on the first board that no command makes yet.
    template <typename Change> core::Model with(Change change) const {
        auto changed = model();
        auto layout = *changed.layouts.front();
        change(layout);
        changed.layouts.front() = std::make_shared<const Layout>(std::move(layout));
        return changed;
    }
};

std::set<std::string> names(const Value &joined) {
    std::set<std::string> result;
    for (const auto &hole : list(joined, "holes"))
        result.insert(*hole.as<std::string>());
    return result;
}

std::size_t count(const Value &preview, const std::string &reason) {
    return std::size_t(std::ranges::count_if(list(preview, "legs"), [&](const Value &leg) { return text(leg, "reason") == reason; }));
}

bool starts(const std::string &text, const std::string &with) { return text.starts_with(with); }

// The model with a chip `U1` of 14 legs in two rows that are 0.3 in apart, which the library does not have, in its circuit.
core::Model with_chip(const core::Model &model) {
    const auto file = insert_work::changed(insert_work::builtin("arduino-nano"), [](Value &all) {
        insert_work::at(all, "id") = insert_work::text("chip-14");
        auto &electronic = insert_work::at(all, "electronic");
        json::Array pads, pins;
        for (int leg = 0; leg < 14; ++leg) {
            auto pad = std::get<json::Array>(insert_work::at(electronic, "pads").content).front();
            const auto number = std::to_string(leg + 1);
            insert_work::at(pad, "pin") = insert_work::text(number);
            insert_work::at(pad, "at") = Value{json::Array{Value{double(leg % 7) * 2.54}, Value{leg < 7 ? -3.81 : 3.81}}};
            pads.push_back(std::move(pad));
            pins.push_back(Value{json::Object{{"number", insert_work::text(number)}, {"name", insert_work::text(number)}, {"role", insert_work::text("io")}}});
        }
        insert_work::at(electronic, "pads") = Value{std::move(pads)};
        insert_work::at(electronic, "pins") = Value{std::move(pins)};
    });
    const auto read = library::read_part(file);
    if (const auto *refused = std::get_if<core::Refusal>(&read))
        throw std::runtime_error(refused->reason);
    auto result = model;
    library::keep(result, std::get<library::Part>(read));
    return result;
}

} // namespace

// --- R-ELEC-003

TEST(ProtoBoards, HolesAndTheirGroupsOfEachType) {
    const auto of = [](const Layout &layout) {
        const auto holes = core::electronics::holes_of(layout);
        return std::pair{holes.all.size(), holes.joined.size()};
    };
    using Counts = std::pair<std::size_t, std::size_t>;
    EXPECT_EQ(of(board("breadboard-full")), Counts(830, 130));
    EXPECT_EQ(of(board("breadboard-half")), Counts(400, 64));
    EXPECT_EQ(of(board("breadboard-mini")), Counts(170, 34));
    EXPECT_EQ(of(board("perfboard", 24, 18)), Counts(432, 432));
    EXPECT_EQ(of(board("stripboard", 24, 18)), Counts(432, 18));
    EXPECT_EQ(of(board("buspattern", 30, 10)), Counts(420, 64));
    for (const auto &strip : core::electronics::holes_of(board("stripboard", 24, 18)).joined)
        EXPECT_EQ(strip.holes.size(), 24u);
}

TEST(ProtoBoards, HolesAreWhereTheMakerPutsThem) {
    const auto holes = core::electronics::holes_of(board("breadboard-half"));
    const auto at = [&](const std::string &name) { return holes.named(name)->at; };
    EXPECT_NEAR(at("a2").x - at("a1").x, 2.54, 1e-9);
    EXPECT_NEAR(at("b1").y - at("a1").y, 2.54, 1e-9);
    EXPECT_NEAR(at("f1").y - at("e1").y, 7.62, 1e-9);
    EXPECT_GT(at("-1").y, at("+1").y); // from the top: minus, plus, j to a, minus, plus
    EXPECT_GT(at("+1").y, at("j1").y);
    EXPECT_GT(at("a1").y, at("bottom-1").y);
    EXPECT_GT(at("bottom-1").y, at("bottom+1").y);
    EXPECT_NEAR(at("+1").x, (at("a1").x + at("a2").x) / 2, 1e-9);     // rail holes lie between the columns of a half board
    EXPECT_NEAR(at("+6").x - at("+5").x, 2 * 2.54, 1e-9);             // in groups of five
    for (const auto *type : {"breadboard-full", "breadboard-half", "breadboard-mini"}) {
        const auto all = core::electronics::holes_of(board(type));
        for (const auto &hole : all.all) {
            EXPECT_LT(std::abs(hole.at.x), all.width / 2) << type << hole.name;
            EXPECT_LT(std::abs(hole.at.y), all.height / 2) << type << hole.name;
        }
    }
}

TEST(ProtoBoards, SizesFromOneToAHundred) {
    Proto work;
    EXPECT_EQ(work.add("perfboard", R"("columns":100,"rows":100)"), "ok");
    EXPECT_EQ(work.add("stripboard", R"("columns":1,"rows":1)"), "ok");
    EXPECT_EQ(work.add("buspattern", R"("columns":100)"), "ok");
    const auto before = work.file();
    for (const auto &[type, size] : std::vector<std::pair<std::string, std::string>>{{"perfboard", R"("columns":0,"rows":10)"},
                                                                                     {"stripboard", R"("columns":101,"rows":10)"},
                                                                                     {"buspattern", R"("columns":101)"}})
        EXPECT_TRUE(starts(work.add(type, size), "size_out_of_range")) << type << size;
    EXPECT_EQ(work.file(), before);
}

TEST(ProtoBoards, OneCircuitOnSeveralBoards) {
    Proto work;
    work.circuit();
    EXPECT_EQ(work.add("breadboard-half"), "ok");
    const auto first = work.layout();
    EXPECT_EQ(work.add("perfboard", R"("columns":24,"rows":18)"), "ok");
    EXPECT_EQ(work.model().netlist->nets.size(), 6u);
    EXPECT_EQ(core::electronics::connections(*work.model().netlist), 10u);
    EXPECT_EQ(list(Proto::answer(work.model(), "proto_board"), "unplaced").size(), 6u);
    EXPECT_TRUE(work.layout(1).placements.empty());
    EXPECT_TRUE(work.layout(1).wires.empty());
    EXPECT_EQ(json::write(core::electronics::to_json(work.layout())), json::write(core::electronics::to_json(first)));
    // A part put on one board is still to be placed on the other.
    work.put("R1", R"("hole":"a18","to_hole":"a22")");
    EXPECT_TRUE(work.layout(1).placements.empty());
}

TEST(ProtoBoards, RailsCarryTheSupplyAndGround) {
    Proto work;
    work.circuit();
    EXPECT_EQ(work.add("breadboard-half"), "ok");
    std::vector<std::string> shown;
    for (const auto &rail : list(work.view("proto_board"), "rails"))
        shown.push_back(text(rail, "rail") + ":" + text(rail, "shown"));
    EXPECT_EQ(shown, (std::vector<std::string>{"-:GND", "+:5V", "bottom-:", "bottom+:"}));

    // A part in a rail without a net gives it one; the member can change it and take it off.
    work.put("LDR1", R"("hole":"bottom+3","to_hole":"a10")");
    EXPECT_EQ(work.layout().rails.at("bottom+"), "net-1");
    work.good(make("set_rail_net", R"({"layout":"layout-1","rail":"bottom+","net":"net-6"})"));
    EXPECT_EQ(work.layout().rails.at("bottom+"), "net-6");
    work.good(make("set_rail_net", R"({"layout":"layout-1","rail":"bottom+","net":""})"));
    EXPECT_FALSE(work.layout().rails.contains("bottom+"));
    EXPECT_NE(work.run(make("set_rail_net", R"({"layout":"layout-1","rail":"+","net":"net-99"})")), "ok");

    Proto empty;
    EXPECT_EQ(empty.add("breadboard-full"), "ok");
    EXPECT_TRUE(empty.layout().rails.empty());

    Proto mini;
    mini.circuit();
    EXPECT_EQ(mini.add("breadboard-mini"), "ok");
    EXPECT_NE(mini.run(make("set_rail_net", R"({"layout":"layout-1","rail":"+","net":"net-1"})")), "ok");
    EXPECT_TRUE(mini.layout().rails.empty());
}

TEST(ProtoBoards, RailsAndPlacesSurviveTheFile) {
    Proto work;
    work.circuit();
    EXPECT_EQ(work.add("breadboard-half"), "ok");
    work.put("R1", R"("hole":"a18","to_hole":"a22")");
    const auto written = work.file();
    const auto read = core::from_json(*json::parse(written));
    ASSERT_TRUE(std::holds_alternative<core::Model>(read));
    EXPECT_EQ(json::write(core::to_json(std::get<core::Model>(read))), written);
}

TEST(ProtoBoards, ABoardIsTakenAwayAndTheCircuitStays) {
    Proto work;
    work.circuit();
    EXPECT_EQ(work.add("breadboard-mini"), "ok");
    const auto before = work.file();
    work.good(make("delete_layout", R"({"layout":"layout-1"})"));
    EXPECT_TRUE(work.model().layouts.empty());
    EXPECT_EQ(work.model().netlist->parts.size(), 6u);
    work.document.undo();
    EXPECT_EQ(work.file(), before);
    EXPECT_EQ(work.add("milled", R"("width":80,"height":60)"), "ok");
    EXPECT_NE(work.run(make("delete_layout", R"({"layout":"layout-2"})")), "ok");
}

// --- R-ELEC-004

TEST(ProtoParts, ANanoAcrossTheMiddleGap) {
    Proto work;
    EXPECT_EQ(work.add("breadboard-half"), "ok");
    const auto ghost = work.view("hole_preview", R"("library":"arduino-nano","hole":"d1")");
    EXPECT_EQ(number(ghost, "good"), 30) << json::write(ghost).substr(0, 600);
    work.put("arduino-nano", R"("hole":"d1")");
    std::set<std::string> holes;
    for (const auto &[pin, hole] : work.layout().placements.front().holes)
        holes.insert(hole);
    std::set<std::string> wanted;
    for (int column = 1; column <= 15; ++column)
        wanted.insert({"d" + std::to_string(column), "h" + std::to_string(column)});
    EXPECT_EQ(holes, wanted);

    const auto before = work.file();
    EXPECT_TRUE(starts(work.place("arduino-nano", R"("hole":"d17")"), "off_board"));
    EXPECT_TRUE(starts(work.place("arduino-nano", R"("hole":"d10")"), "hole_used"));
    EXPECT_EQ(count(work.view("hole_preview", R"("library":"arduino-nano","hole":"d10")"), "hole_used"), 12u);
    EXPECT_EQ(work.file(), before);
}

TEST(ProtoParts, AChipBelongsAcrossTheMiddleGap) {
    Proto work;
    EXPECT_EQ(work.add("breadboard-half"), "ok");
    const auto model = with_chip(work.model());
    const auto beside = Proto::answer(model, "hole_preview", R"("library":"chip-14","hole":"a3")");
    EXPECT_EQ(text(beside, "reason"), "not_straddling");
    EXPECT_NE(text(beside, "text").find("across the gap"), std::string::npos);
    const auto across = Proto::answer(model, "hole_preview", R"("library":"chip-14","hole":"e3")");
    EXPECT_EQ(text(across, "reason"), "") << text(across, "text");
    EXPECT_EQ(number(across, "good"), 14);
}

TEST(ProtoParts, ALeadPartStretches) {
    Proto work;
    work.circuit();
    EXPECT_EQ(work.add("breadboard-half"), "ok");
    const auto before = work.file();
    const auto refused = work.place("R1", R"("hole":"a18","to_hole":"e18")");
    EXPECT_EQ(refused, "shorted: Both leads of R1 are in column 18, so it does nothing.");
    EXPECT_NE(work.place("R1", R"("hole":"a18","to_hole":"a31")"), "ok");
    EXPECT_TRUE(starts(work.place("R1", R"("hole":"a18","to_hole":"a31")"), "off_board"));
    EXPECT_TRUE(starts(work.place("R1", R"("hole":"a18","to_hole":"a19")"), "lead_span"));
    EXPECT_EQ(work.file(), before);

    work.put("R1", R"("hole":"a18","to_hole":"a22")");
    const auto &placed = work.layout().placements.front();
    EXPECT_EQ(placed.holes.front().second, "a18");
    EXPECT_EQ(placed.holes.back().second, "a22");
    const auto view = work.view("proto_board");
    const auto part = list(view, "parts").front();
    EXPECT_NEAR(number(part, "span"), 4, 1e-9);
    EXPECT_EQ(list(view, "unplaced").size(), 5u);
    work.document.undo();
    EXPECT_EQ(work.file(), before);
}

TEST(ProtoParts, APartUnderThePointerFindsTheNearestHole) {
    Proto work;
    work.circuit();
    EXPECT_EQ(work.add("breadboard-half"), "ok");
    const auto holes = core::electronics::holes_of(work.layout());
    const auto a = holes.named("c10")->at, b = holes.named("c14")->at;
    work.put("R1", R"("hole":"c10","to_hole":"c14")");
    // Moved by its middle, it keeps its span and snaps.
    const auto ghost = work.view("hole_preview", R"("part":"R1","x":)" + std::to_string(((a.x + b.x) / 2) + 2.9) + R"(,"y":)" + std::to_string(a.y - 2.2));
    const auto legs = list(ghost, "legs");
    EXPECT_EQ(text(legs.front(), "hole"), "b11");
    EXPECT_EQ(text(legs.back(), "hole"), "b15");
    EXPECT_EQ(text(ghost, "reason"), "");
    // Turned with R it stands across the rows, where one column would join its leads or the span no longer fits.
    const auto turned = work.view("hole_preview", R"("part":"R1","x":)" + std::to_string((a.x + b.x) / 2) + R"(,"y":0,"rotation":90)");
    EXPECT_EQ(text(turned, "reason"), "") << text(turned, "text");
}

TEST(ProtoParts, LegsThatMissTheGridAreRefused) {
    Proto work;
    EXPECT_EQ(work.add("perfboard", R"("columns":24,"rows":18)"), "ok");
    const auto refused = work.place("jst-ph-2", R"("hole":"c5")");
    EXPECT_TRUE(starts(refused, "off_grid")) << refused;
    EXPECT_FALSE(work.model().netlist && !work.model().netlist->parts.empty());
}

// --- R-ELEC-005

TEST(JoinedHoles, AColumnWithItsPartsAndNet) {
    Proto work;
    work.circuit();
    EXPECT_EQ(work.add("breadboard-half"), "ok");
    work.put("LDR1", R"("hole":"h21","to_hole":"h19")");
    work.put("R2", R"("hole":"i19","to_hole":"-19")");
    const auto joined = work.view("joined_holes", R"("hole":"g19")");
    EXPECT_EQ(names(joined), (std::set<std::string>{"f19", "g19", "h19", "i19", "j19"}));
    std::set<std::string> parts;
    for (const auto &leg : list(joined, "legs"))
        parts.insert(text(leg, "part"));
    EXPECT_EQ(parts, (std::set<std::string>{"LDR1", "R2"}));
    ASSERT_EQ(list(joined, "nets").size(), 1u);
    EXPECT_EQ(text(list(joined, "nets").front(), "shown"), "A0");
    // What the board view already holds says the same, so that nothing is asked while the pointer moves.
    const auto view = work.view("proto_board");
    for (const auto &hole : list(view, "holes"))
        if (text(hole, "hole") == "g19")
            EXPECT_EQ(list(list(view, "joined")[std::size_t(number(hole, "group"))], "legs").size(), 2u);
}

TEST(JoinedHoles, CutsAndBridges) {
    Proto strip;
    EXPECT_EQ(strip.add("stripboard", R"("columns":24,"rows":18)"), "ok");
    const auto cut = strip.with([](Layout &layout) { layout.cuts.emplace_back("c10"); });
    const auto right = names(Proto::answer(cut, "joined_holes", R"("hole":"c12")"));
    EXPECT_EQ(right.size(), 14u);
    EXPECT_TRUE(right.contains("c11") && right.contains("c24") && !right.contains("c10"));
    EXPECT_EQ(names(Proto::answer(cut, "joined_holes", R"("hole":"c1")")).size(), 9u);

    Proto perf;
    EXPECT_EQ(perf.add("perfboard", R"("columns":24,"rows":18)"), "ok");
    const auto soldered = perf.with([](Layout &layout) { layout.bridges.push_back({"d4", "d5"}); });
    EXPECT_EQ(names(Proto::answer(soldered, "joined_holes", R"("hole":"d5")")), (std::set<std::string>{"d4", "d5"}));
    const auto wired = perf.with([](Layout &layout) { auto &wire = layout.wires.emplace_back();
        wire.from = "d4";
        wire.to = "d5"; });
    EXPECT_EQ(names(Proto::answer(wired, "joined_holes", R"("hole":"d5")")), (std::set<std::string>{"d5"}));
    EXPECT_EQ(list(Proto::answer(wired, "joined_holes", R"("hole":"d5")"), "wires").size(), 1u);
}

TEST(JoinedHoles, AHoleThatIsNotThere) {
    Proto work;
    EXPECT_EQ(work.add("breadboard-mini"), "ok");
    EXPECT_NE(text(work.view("joined_holes", R"("hole":"+1")"), "problem"), "");
}
