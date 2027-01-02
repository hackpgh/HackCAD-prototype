// What the tests of the schematic share: a drawing read back as a person does, what must not be on each other, and circuits at random.
#pragma once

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
#include <memory>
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

namespace schematic_work {

using namespace proto_work;
using namespace core::electronics::schematic;
using core::electronics::Net;
using core::electronics::Netlist;
using core::electronics::Part;
using core::electronics::Pin;

using Groups = std::set<std::set<std::string>>;

inline std::shared_ptr<const library::Electronic> by_library(const Part &part) {
    const auto *found = library::find_part(library::builtin_library(), part.library);
    return found && found->electronic ? std::shared_ptr<const library::Electronic>(std::shared_ptr<const void>(), &*found->electronic) : nullptr;
}

inline std::string where(At at) { return std::to_string(at.x) + "," + std::to_string(at.y); }

/** Whether a place is on a level or upright line, its ends counted. */
inline bool is_on(At at, const Stroke &line) {
    const auto [a, b] = std::pair(line.points.front(), line.points.back());
    return std::min(a.x, b.x) <= at.x && at.x <= std::max(a.x, b.x) && std::min(a.y, b.y) <= at.y && at.y <= std::max(a.y, b.y);
}
inline bool is_end(At at, const Stroke &line) { return at == line.points.front() || at == line.points.back(); }

/** Whether a line runs through the inside of a box. */
inline bool runs_through(const Stroke &line, const Box &box) {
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
inline Groups read_back(const Drawing &sheet, std::vector<std::string> &doubts) {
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

inline Groups groups_of(const Netlist &netlist) {
    Groups result;
    for (const auto &net : netlist.nets)
        if (!net.pins.empty())
            result.emplace(net.pins.begin(), net.pins.end());
    return result;
}

/** All that must not be on each other, and that everything of the netlist is there once. */
inline void expect_clear(const Netlist &netlist, const Drawing &sheet) {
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

inline Pin pin(const std::string &number, const std::string &name = {}, const std::string &role = {}) { return {.number = number, .name = name, .role = role}; }

/** Only what the generator gives itself, so that the circuits are the same on every system. */
struct Dice {
    std::mt19937 engine;
    std::size_t below(std::size_t count) { return engine() % count; }
    bool one_in(std::size_t count) { return below(count) == 0; }
};

inline Part some_part(Dice &dice, std::size_t number) {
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

inline Netlist some_circuit(Dice &dice, std::size_t parts) {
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

inline const DrawnPart &drawn(const Drawing &sheet, const std::string &name) { return *std::ranges::find(sheet.parts, name, &DrawnPart::designator); }

inline std::string label_of(const DrawnPart &part) { return std::ranges::find(part.texts, "label", &Text::kind)->text; }

} // namespace schematic_work
