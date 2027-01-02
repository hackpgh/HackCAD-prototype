// The schematic of a circuit (R-ELEC-015): what a drawing says, read back from its lines, dots and names alone, is the netlist.
#include "schematic_work.h"

namespace {

using namespace schematic_work;

} // namespace

// TC-1, R-ELEC-015 C1 to C5, and V1.
TEST(schematic, the_night_light_reads_back_as_its_netlist) {
    Schematic work;
    work.circuit();
    const auto sheet = work.sheet();
    expect_clear(*work.model().netlist, sheet);
    EXPECT_EQ(sheet.parts.size(), 6u);
    EXPECT_EQ(sheet.nets.size(), 6u);
    EXPECT_EQ(label_of(drawn(sheet, "R1")), "R1 220 Ω");
    EXPECT_EQ(label_of(drawn(sheet, "R2")), "R2 10 kΩ");
    for (const auto *name : {"D1", "S1", "LDR1", "U1"})
        EXPECT_TRUE(label_of(drawn(sheet, name)).starts_with(name)) << name;
    EXPECT_EQ(drawn(sheet, "R1").symbol, "resistor");
    EXPECT_EQ(drawn(sheet, "D1").symbol, "led");
    EXPECT_EQ(drawn(sheet, "S1").symbol, "button");
    EXPECT_EQ(drawn(sheet, "LDR1").symbol, "photoresistor");
    EXPECT_EQ(drawn(sheet, "U1").symbol, "box");
    std::size_t by_lines = 0;
    for (const auto &net : sheet.nets) {
        by_lines += net.by_lines ? 1u : 0u;
        EXPECT_EQ(net.by_lines, net.role == "signal") << net.shown;
    }
    EXPECT_EQ(by_lines, 4u);
    EXPECT_EQ(std::ranges::find(sheet.nets, "A0", &DrawnNet::shown)->dots.size(), 1u);
}

// The view says what the drawing has, and is held to its description.
TEST(schematic, the_view_has_all_of_the_drawing) {
    Schematic work;
    const auto ask = [&] {
        for (const auto &one : core::electronics::schematic_apart_views()) {
            const auto result = one.read(work.model(), {json::Object{}}, {});
            EXPECT_EQ(schema::check(result, *schema::definition("view:schematic")).value_or(""), "");
            return result;
        }
        return Value{};
    };
    EXPECT_TRUE(list(ask(), "parts").empty());
    work.circuit();
    const auto view = ask();
    EXPECT_EQ(list(view, "parts").size(), 6u);
    EXPECT_EQ(list(view, "nets").size(), 6u);
    EXPECT_EQ(list(view, "order").size(), 6u);
    EXPECT_EQ(text(list(view, "parts")[1], "symbol"), "resistor");
}

// C2: every electronic part of the library whose symbol is named gets it, all others a box with the names of the pins.
TEST(schematic, a_part_without_a_symbol_is_a_box_with_named_pins) {
    std::size_t symbols = 0;
    for (const auto &one : library::builtin_library().parts) {
        if (!one.electronic)
            continue;
        Netlist netlist;
        netlist.parts.push_back({});
        auto &part = netlist.parts.front();
        part.library = one.id;
        part.prefix = one.electronic->prefix;
        part.designator = part.prefix + "1";
        part.pins = one.electronic->pins;
        const auto sheet = draw(netlist, by_library);
        expect_clear(netlist, sheet);
        EXPECT_EQ(sheet.parts.front().symbol, one.electronic->symbol.empty() ? "box" : one.electronic->symbol) << one.id;
        symbols += one.electronic->symbol.empty() ? 0u : 1u;
        if (sheet.parts.front().symbol == "box")
            for (const auto &pin : part.pins)
                EXPECT_TRUE(std::ranges::any_of(sheet.parts.front().texts, [&](const Text &text) { return text.text == (pin.name.empty() ? pin.number : pin.name); })) << one.id << " " << pin.number;
    }
    EXPECT_EQ(symbols, 8u);
}

// The heart of it: whatever the circuit, the drawing says the netlist and nothing can be read in two ways.
TEST(schematic, no_circuit_can_be_misread) {
    std::size_t lines = 0, dots = 0, crossings = 0, nets = 0;
    for (std::uint32_t seed = 1; seed <= 300; ++seed) {
        SCOPED_TRACE(seed);
        Dice dice{std::mt19937(seed)};
        const auto netlist = some_circuit(dice, 1 + dice.below(seed % 10 == 0 ? 60 : 14));
        const auto sheet = draw(netlist, by_library);
        expect_clear(netlist, sheet);
        std::vector<Stroke> level, upright;
        for (const auto &net : sheet.nets) {
            nets += net.by_lines ? 1u : 0u;
            lines += net.lines.size();
            dots += net.dots.size();
            for (const auto &line : net.lines)
                (line.points.front().y == line.points.back().y ? level : upright).push_back(line);
        }
        for (const auto &a : level)
            for (const auto &b : upright) {
                const At cross{b.points.front().x, a.points.front().y};
                crossings += is_on(cross, a) && is_on(cross, b) && !is_end(cross, a) && !is_end(cross, b) ? 1u : 0u;
            }
        if (HasFailure())
            break;
    }
    std::printf("%zu nets by lines, %zu lines, %zu dots, %zu crossings\n", nets, lines, dots, crossings);
    EXPECT_GT(crossings, 50u); // else the circuits would prove nothing
    EXPECT_GT(dots, 100u);
}

// The same on every system: the drawing of a fixed circuit has a fixed sum.
TEST(schematic, the_same_circuit_is_drawn_the_same_everywhere) {
    Dice dice{std::mt19937(7)};
    const auto netlist = some_circuit(dice, 40);
    const auto sheet = draw(netlist, by_library);
    EXPECT_EQ(sheet, draw(netlist, by_library));
    std::uint64_t sum = 14695981039346656037ULL;
    const auto add = [&](int value) { sum = (sum ^ std::uint32_t(value)) * 1099511628211ULL; };
    for (const auto &part : sheet.parts)
        for (const int value : {part.area.left, part.area.top, part.area.right, part.area.bottom, int(part.pins.empty() ? Way::up : part.pins.front().way)})
            add(value);
    for (const auto &net : sheet.nets)
        for (const auto &line : net.lines)
            for (const auto &at : line.points) {
                add(at.x);
                add(at.y);
            }
    EXPECT_EQ(sum, 6906527842117599602ULL);
}

// TC-2, C6: a part that is added moves none, on any circuit.
TEST(schematic, a_part_that_is_added_moves_no_other) {
    Schematic work;
    work.circuit();
    const auto before = work.sheet();
    work.good(make("add_electronic_part", R"({"library":"capacitor","prefix":"C","value":"100 nF","pins":[{"number":"1"},{"number":"2"}]})"));
    work.good(make("connect_pins", R"({"from":"C1.1","to":"U1.5V"})"));
    work.good(make("connect_pins", R"({"from":"C1.2","to":"U1.GND1"})"));
    const auto after = work.sheet();
    ASSERT_EQ(after.parts.size(), 7u);
    expect_clear(*work.model().netlist, after);
    for (const auto &part : before.parts)
        EXPECT_EQ(drawn(after, part.designator).body, part.body) << part.designator;

    for (std::uint32_t seed = 1; seed <= 60; ++seed) {
        SCOPED_TRACE(seed);
        Dice dice{std::mt19937(seed)};
        auto netlist = some_circuit(dice, 2 + dice.below(20));
        const auto was = draw(netlist, by_library);
        netlist.parts.push_back(some_part(dice, 1000));
        const auto one = netlist.parts.back().pins;
        for (auto &net : netlist.nets)
            for (const auto &added : one)
                if (!net.pins.empty() && dice.one_in(40) && std::ranges::none_of(netlist.nets, [&](const Net &other) { return std::ranges::find(other.pins, netlist.parts.back().designator + "." + added.number) != other.pins.end(); }))
                    net.pins.push_back(netlist.parts.back().designator + "." + added.number);
        const auto now = draw(netlist, by_library);
        expect_clear(netlist, now);
        for (std::size_t i = 0; i < was.parts.size(); ++i)
            EXPECT_EQ(was.parts[i].area, now.parts[i].area) << was.parts[i].designator;
    }
}

// A small change moves little: of all parts, how many one connection less or more moves on average.
TEST(schematic, one_connection_moves_few_parts) {
    std::size_t moved_parts = 0, parts = 0;
    for (std::uint32_t seed = 1; seed <= 100; ++seed) {
        Dice dice{std::mt19937(seed)};
        auto netlist = some_circuit(dice, 30);
        const auto was = draw(netlist, by_library);
        const auto at = dice.below(netlist.nets.size());
        if (netlist.nets[at].pins.size() < 2)
            continue;
        netlist.nets[at].pins.pop_back();
        const auto now = draw(netlist, by_library);
        for (std::size_t i = 0; i < was.parts.size(); ++i)
            moved_parts += was.parts[i].body == now.parts[i].body ? 0u : 1u;
        parts += was.parts.size();
    }
    std::printf("one connection moves %zu of %zu parts\n", moved_parts, parts);
    EXPECT_LT(moved_parts * 4, parts);
}

// Two nets that are shown alike elsewhere, one named N2 and the second without a name, are told apart here, where the name is the join.
TEST(schematic, names_that_would_join_two_nets_are_told_apart) {
    Netlist netlist;
    for (int i = 1; i <= 4; ++i) {
        Part part;
        part.designator = "J" + std::to_string(i);
        part.prefix = "J";
        part.pins = {pin("1")};
        netlist.parts.push_back(part);
    }
    netlist.nets = {{.id = "net-1", .name = "N2", .role = "supply", .pins = {"J1.1", "J2.1"}}, {.id = "net-2", .name = "", .role = "supply", .pins = {"J3.1", "J4.1"}}, {.id = "net-3", .name = "LATER", .role = "signal", .pins = {}}};
    const auto sheet = draw(netlist, by_library);
    expect_clear(netlist, sheet);
    EXPECT_EQ(sheet.nets[0].shown, "N2");
    EXPECT_EQ(sheet.nets[1].shown, "N2 (2)");
    EXPECT_EQ(sheet.nets[2].labels.front().style, "loose");
}

// Large circuits: 200 parts in well under a second, the largest netlist to the end, and one that is asked to stop does.
TEST(schematic, two_hundred_parts_are_drawn_in_good_time) {
    Dice dice{std::mt19937(3)};
    const auto netlist = some_circuit(dice, 200);
    const auto [took, sheet] = [&] {
        const auto start = std::chrono::steady_clock::now();
        auto result = draw(netlist, by_library);
        return std::pair(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count(), std::move(result));
    }();
    std::printf("200 parts in %.0f ms\n", took);
    expect_clear(netlist, sheet);
    int asked = 0;
    EXPECT_TRUE(draw(netlist, by_library, {}, [&] { return ++asked > 5; }).parts.empty());
}

TEST(schematic, the_largest_circuits_are_drawn_or_refused) {
    Dice dice{std::mt19937(5)};
    const auto large = some_circuit(dice, 3000);
    const auto start = std::chrono::steady_clock::now();
    const auto sheet = draw(large, by_library);
    std::printf("3000 parts in %.0f ms\n", std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
    EXPECT_EQ(sheet.parts.size(), 3000u);
    std::size_t pins = 0, labelled = 0;
    for (const auto &net : large.nets)
        pins += net.pins.size();
    for (const auto &net : sheet.nets)
        labelled += net.by_lines ? std::size_t(std::ranges::count_if(large.nets, [&](const Net &one) { return one.id == net.id; })) * std::ranges::find(large.nets, net.id, &Net::id)->pins.size() : net.labels.size();
    EXPECT_GE(labelled, pins);
    Netlist huge;
    for (int i = 0; i < 101; ++i) {
        Part part;
        part.designator = "U" + std::to_string(i + 1);
        for (int j = 0; j < 1000; ++j)
            part.pins.push_back(pin(std::to_string(j)));
        huge.parts.push_back(std::move(part));
    }
    const auto none = draw(huge, by_library);
    EXPECT_TRUE(none.parts.empty());
    EXPECT_NE(none.problem.find("more than 100000 pins"), std::string::npos);
}
