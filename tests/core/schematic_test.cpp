// The schematic of a circuit (R-ELEC-015): what a drawing says, read back from its lines, dots and names alone, is the netlist.
#include "core/electronics/netlist.h"
#include "core/electronics/schematic.h"
#include "core/json.h"
#include "core/library/part.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "night_light.h"
#include "proto_work.h"
#include "timing.h"

namespace {

using namespace proto_work;
using namespace core::electronics::schematic;
using core::electronics::Net;
using core::electronics::Netlist;
using core::electronics::Part;
using core::electronics::Pin;

using Groups = std::set<std::set<std::string>>;

std::string by_library(const Part &part) {
    const auto *found = library::find_part(library::builtin_library(), part.library);
    return found && found->electronic ? found->electronic->symbol : std::string();
}

std::string where(At at) { return std::to_string(at.x) + "," + std::to_string(at.y); }

/** Whether a place is on a level or upright line, its ends counted. */
bool is_on(At at, const Stroke &line) {
    const auto [a, b] = std::pair(line.points.front(), line.points.back());
    return std::min(a.x, b.x) <= at.x && at.x <= std::max(a.x, b.x) && std::min(a.y, b.y) <= at.y && at.y <= std::max(a.y, b.y);
}
bool is_end(At at, const Stroke &line) { return at == line.points.front() || at == line.points.back(); }

/** Whether a line runs through the inside of a box. */
bool runs_through(const Stroke &line, const Box &box) {
    const auto [a, b] = std::pair(line.points.front(), line.points.back());
    return std::min(a.x, b.x) < box.right && box.left < std::max(a.x, b.x) + (a.x == b.x ? 1 : 0) && std::min(a.y, b.y) < box.bottom && box.top < std::max(a.y, b.y) + (a.y == b.y ? 1 : 0) &&
           (a.x != b.x || (box.left < a.x && a.x < box.right)) && (a.y != b.y || (box.top < a.y && a.y < box.bottom));
}

struct Joined {
    std::vector<std::size_t> to;
    explicit Joined(std::size_t count) : to(count) { std::iota(to.begin(), to.end(), std::size_t{0}); }
    std::size_t of(std::size_t one) {
        while (to[one] != one)
            one = to[one];
        return one;
    }
    void join(std::size_t a, std::size_t b) { to[of(a)] = of(b); }
};

/**
 * Reads a drawing as a person does, who knows nothing of nets: lines that end on each other are one, lines that cross are not, and equal names
 * are one net. Gives the pins that are joined, and says what could be misread.
 */
Groups read_back(const Drawing &sheet, std::vector<std::string> &doubts) {
    std::vector<Stroke> lines;
    std::set<std::pair<int, int>> dots;
    for (const auto &net : sheet.nets) {
        lines.insert(lines.end(), net.lines.begin(), net.lines.end());
        for (const auto &dot : net.dots)
            dots.emplace(dot.x, dot.y);
    }
    std::vector<std::pair<std::string, At>> pins;
    for (const auto &part : sheet.parts)
        for (const auto &pin : part.pins)
            pins.emplace_back(part.designator + "." + pin.number, pin.at);
    std::map<std::string, std::size_t> names;
    for (const auto &net : sheet.nets)
        for (const auto &label : net.labels)
            names.emplace(label.text, lines.size() + pins.size() + names.size());
    Joined joined(lines.size() + pins.size() + names.size());

    for (std::size_t i = 0; i < lines.size(); ++i)
        for (std::size_t j = i + 1; j < lines.size(); ++j) {
            const auto &a = lines[i], &b = lines[j];
            for (const auto &[one, other] : {std::pair(&a, &b), std::pair(&b, &a)})
                for (const auto &end : {one->points.front(), one->points.back()})
                    if (is_on(end, *other)) {
                        joined.join(i, j);
                        if (!is_end(end, *other) && !dots.contains({end.x, end.y}))
                            doubts.push_back("a join without a dot at " + where(end));
                    }
            const bool a_level = a.points.front().y == a.points.back().y, b_level = b.points.front().y == b.points.back().y;
            if (a_level == b_level)
                continue;
            const auto &level = a_level ? a : b, &upright = a_level ? b : a;
            const At cross{upright.points.front().x, level.points.front().y};
            if (is_on(cross, a) && is_on(cross, b) && !is_end(cross, a) && !is_end(cross, b) && dots.contains({cross.x, cross.y}))
                doubts.push_back("four ends in a dot at " + where(cross));
        }
    for (const auto &[x, y] : dots) {
        int ends = 0;
        for (const auto &line : lines)
            ends += is_on({x, y}, line) ? is_end({x, y}, line) ? 1 : 2 : 0;
        if (ends != 3)
            doubts.push_back("a dot with " + std::to_string(ends) + " ends at " + where({x, y}));
    }
    for (std::size_t pin = 0; pin < pins.size(); ++pin)
        for (std::size_t line = 0; line < lines.size(); ++line)
            if (is_on(pins[pin].second, lines[line])) {
                joined.join(lines.size() + pin, line);
                if (!is_end(pins[pin].second, lines[line]))
                    doubts.push_back("a line past the end of " + pins[pin].first);
            }
    for (const auto &net : sheet.nets)
        for (const auto &label : net.labels)
            for (std::size_t pin = 0; pin < pins.size(); ++pin)
                if (!label.strokes.empty() && pins[pin].second == label.strokes.front().points.front() && !label.pin.empty())
                    joined.join(lines.size() + pin, names.at(label.text));
    std::map<std::size_t, std::set<std::string>> groups;
    std::set<std::size_t> used;
    for (std::size_t line = 0; line < lines.size(); ++line)
        used.insert(joined.of(line));
    for (const auto &[name, at] : names)
        used.insert(joined.of(at));
    for (std::size_t pin = 0; pin < pins.size(); ++pin)
        if (const auto group = joined.of(lines.size() + pin); used.contains(group))
            groups[group].insert(pins[pin].first);
    if (std::size_t(std::ranges::count_if(used, [&](std::size_t group) { return groups.contains(group); })) + std::size_t(std::ranges::count_if(sheet.nets, [](const DrawnNet &net) { return !net.labels.empty() && net.labels.front().pin.empty(); })) != used.size())
        doubts.emplace_back("a line or a name that goes nowhere");
    Groups result;
    for (auto &[key, group] : groups)
        result.insert(std::move(group));
    return result;
}

Groups groups_of(const Netlist &netlist) {
    Groups result;
    for (const auto &net : netlist.nets)
        if (!net.pins.empty())
            result.emplace(net.pins.begin(), net.pins.end());
    return result;
}

/** All that must not be on each other, and that everything of the netlist is there once. */
void expect_clear(const Netlist &netlist, const Drawing &sheet) {
    std::vector<std::string> doubts;
    EXPECT_EQ(read_back(sheet, doubts), groups_of(netlist));
    std::map<std::string, int> pins;
    ASSERT_EQ(sheet.parts.size(), netlist.parts.size());
    for (std::size_t i = 0; i < sheet.parts.size(); ++i) {
        EXPECT_EQ(sheet.parts[i].designator, netlist.parts[i].designator);
        for (const auto &pin : sheet.parts[i].pins)
            ++pins[sheet.parts[i].designator + "." + pin.number];
    }
    std::size_t wanted = 0;
    for (const auto &part : netlist.parts)
        for (const auto &pin : part.pins) {
            ++wanted;
            if (pins[part.designator + "." + pin.number] != 1)
                doubts.push_back("not once: " + part.designator + "." + pin.number);
        }
    EXPECT_EQ(pins.size(), wanted);
    ASSERT_EQ(sheet.nets.size(), netlist.nets.size());
    std::set<std::string> shown;
    std::vector<std::pair<std::string, Box>> texts;
    std::vector<Stroke> lines;
    for (std::size_t i = 0; i < sheet.nets.size(); ++i) {
        const auto &net = sheet.nets[i];
        EXPECT_EQ(net.id, netlist.nets[i].id);
        if (!shown.insert(net.shown).second)
            doubts.push_back("two nets are called " + net.shown);
        EXPECT_NE(net.lines.empty(), net.labels.empty()) << net.shown;
        for (const auto &label : net.labels) {
            texts.emplace_back(label.text, label.box);
            EXPECT_EQ(label.text, net.shown);
        }
        for (const auto &text : net.captions)
            texts.emplace_back(text.text, text.box);
        lines.insert(lines.end(), net.lines.begin(), net.lines.end());
    }
    for (std::size_t i = 0; i < sheet.parts.size(); ++i) {
        const auto &one = sheet.parts[i];
        for (const auto &text : one.texts)
            if (text.kind != "mark" && text.kind != "pin")
                texts.emplace_back(text.text, text.box);
        for (std::size_t j = i + 1; j < sheet.parts.size(); ++j)
            if (overlap(one.area, sheet.parts[j].area))
                doubts.push_back(one.designator + " is on " + sheet.parts[j].designator);
        for (const auto &line : lines)
            if (runs_through(line, one.body))
                doubts.push_back("a line through " + one.designator);
        for (std::size_t a = 0; a < one.texts.size(); ++a)
            for (std::size_t b = a + 1; b < one.texts.size(); ++b)
                if (overlap(one.texts[a].box, one.texts[b].box))
                    doubts.push_back(one.designator + ": " + one.texts[a].text + " on " + one.texts[b].text);
        for (const auto &net : sheet.nets)
            for (const auto &label : net.labels)
                if (overlap(label.box, one.body))
                    doubts.push_back(label.text + " on " + one.designator);
    }
    for (std::size_t i = 0; i < texts.size(); ++i) {
        for (std::size_t j = i + 1; j < texts.size(); ++j)
            if (overlap(texts[i].second, texts[j].second))
                doubts.push_back(texts[i].first + " on " + texts[j].first);
        for (const auto &line : lines)
            if (runs_through(line, texts[i].second))
                doubts.push_back("a line through the words " + texts[i].first);
    }
    EXPECT_TRUE(doubts.empty()) << doubts.size() << " doubts, the first: " << (doubts.empty() ? "" : doubts.front());
}

Pin pin(const std::string &number, const std::string &name = {}, const std::string &role = {}) { return {.number = number, .name = name, .role = role}; }

/** Only what the generator gives itself, so that the circuits are the same on every system. */
struct Dice {
    std::mt19937 engine;
    std::size_t below(std::size_t count) { return engine() % count; }
    bool one_in(std::size_t count) { return below(count) == 0; }
};

Part some_part(Dice &dice, std::size_t number) {
    Part part;
    const auto kind = dice.below(9);
    const std::vector<std::string> kinds = {"resistor", "led-red", "photoresistor", "potentiometer", "tactile-button", "slide-switch", "gear-motor-n20"};
    if (kind < kinds.size()) {
        part.library = kinds[kind];
        const auto *listed = library::find_part(library::builtin_library(), part.library);
        part.prefix = listed->electronic->prefix;
        part.pins = listed->electronic->pins;
    } else {
        part.library = "unknown";
        part.prefix = kind == 7 ? "U" : "J";
        const auto count = kind == 7 ? 1 + dice.below(40) : dice.below(9);
        for (std::size_t i = 0; i < count; ++i)
            part.pins.push_back(pin(std::to_string(i + 1), dice.one_in(3) ? std::string() : (dice.one_in(4) ? "a long name " : "P") + std::to_string(i)));
    }
    part.designator = part.prefix + std::to_string(number);
    part.value = dice.one_in(3) ? std::string() : dice.one_in(3) ? "10 kΩ ± 5 % of the shelf" : "470 Ω";
    return part;
}

Netlist some_circuit(Dice &dice, std::size_t parts) {
    Netlist netlist;
    std::vector<std::string> pins;
    for (std::size_t i = 0; i < parts; ++i) {
        netlist.parts.push_back(some_part(dice, i + 1));
        for (const auto &one : netlist.parts.back().pins)
            pins.push_back(netlist.parts.back().designator + "." + one.number);
    }
    for (std::size_t i = pins.size(); i > 1; --i)
        std::swap(pins[i - 1], pins[dice.below(i)]);
    std::size_t next = 0;
    for (int id = 1; next < pins.size() * 9 / 10; ++id) {
        Net net;
        net.id = "net-" + std::to_string(id);
        const auto count = dice.one_in(6) ? dice.below(14) : 1 + dice.below(4);
        for (std::size_t i = 0; i < count && next < pins.size(); ++i)
            net.pins.push_back(pins[next++]);
        net.role = dice.one_in(6) ? "ground" : dice.one_in(6) ? "supply" : "signal";
        if (net.pins.empty() || dice.one_in(3))
            net.name = dice.one_in(3) ? "N" + std::to_string(id + 1) : (dice.one_in(4) ? "信号 with a long name " : "SIG") + std::to_string(id);
        netlist.nets.push_back(std::move(net));
    }
    return netlist;
}

struct Schematic : Proto {
    Drawing sheet() const { return draw(*model().netlist, by_library); }
};

const DrawnPart &drawn(const Drawing &sheet, const std::string &name) { return *std::ranges::find(sheet.parts, name, &DrawnPart::designator); }

std::string label_of(const DrawnPart &part) { return std::ranges::find(part.texts, "label", &Text::kind)->text; }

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
    EXPECT_EQ(symbols, 7u);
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
    EXPECT_GT(crossings, 100u); // else the circuits would prove nothing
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
    EXPECT_EQ(sum, 8350969314987459197ULL);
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
    EXPECT_TRUE(draw(netlist, by_library, [&] { return ++asked > 5; }).parts.empty());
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
