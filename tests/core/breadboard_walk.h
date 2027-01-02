// Walks over a breadboard as somebody with a meter would, and says which pins it really joins (R-ELEC-045). It reads only the names
// of the holes and what a breadboard is known to be: five holes of a column on each side of the gap are one conductor, and so is a
// power rail, either over its whole length or, on many boards with 63 columns, over each half of it. Nothing of the code that makes
// or checks breadboards is used here.
#pragma once

#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"

#include <cctype>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace breadboard_walk {

struct Walk {
    std::map<std::string, std::string> over; // which place leads to which
    std::string end(std::string at) {
        while (over.contains(at) && over[at] != at)
            at = over[at];
        return at;
    }
    void join(const std::string &a, const std::string &b) { over[end(a)] = end(b); }
};

// The conductor that a hole is on, such as "1 low 7" or "2 rail bottom+ left"; empty when a board of this type has no such hole.
inline std::string conductor(const core::electronics::Layout &layout, std::string hole, bool parted) {
    const bool full = layout.type == "breadboard-full";
    std::string board = "1";
    if (hole.size() > 2 && hole[1] == ':') {
        board = hole.substr(0, 1);
        hole = hole.substr(2);
        if (board < "2" || board[0] - '0' > layout.boards)
            return {};
    }
    const auto digits = hole.find_first_of("0123456789");
    if (digits == std::string::npos)
        return {};
    const auto head = hole.substr(0, digits);
    const int number = std::stoi(hole.substr(digits));
    if (head == "+" || head == "-" || head == "bottom+" || head == "bottom-") {
        if (number < 1 || number > (full ? 50 : 25))
            return {};
        return board + " rail " + head + (parted && full ? (number <= 25 ? " left" : " right") : "");
    }
    if (head.size() != 1 || head[0] < 'a' || head[0] > 'j' || number < 1 || number > (full ? 63 : 30))
        return {};
    return board + (head[0] <= 'e' ? " low " : " high ") + std::to_string(number);
}

// Checks that the breadboard joins what the circuit joins and nothing else, for boards with whole and with parted rails; `unmade`
// connections may be open. Returns how many pins it walked to.
inline std::size_t expect_right(const core::electronics::Netlist &netlist, const core::electronics::Layout &layout, std::size_t unmade = 0) {
    std::map<std::string, std::string> net_of, role_of;
    for (const auto &net : netlist.nets) {
        role_of[net.id] = net.role;
        for (const auto &pin : net.pins)
            net_of[pin] = net.id;
    }
    std::size_t count = 0;
    for (const bool parted : {false, true}) {
        Walk walk;
        std::set<std::string> used;
        std::vector<std::pair<std::string, std::string>> pins; // conductor, and the net or the pin itself
        const auto use = [&](const std::string &hole, const std::string &what) {
            EXPECT_TRUE(used.insert(hole).second) << what << " is in the hole " << hole << ", which has something in it";
            const auto place = conductor(layout, hole, parted);
            EXPECT_FALSE(place.empty()) << what << " is in " << hole << ", which is no hole";
            return place;
        };
        for (const auto &placement : layout.placements)
            for (const auto &[pin, hole] : placement.holes) {
                const auto name = placement.part + "." + pin;
                const auto net = net_of.find(name);
                pins.emplace_back(use(hole, name), net == net_of.end() ? "only " + name : net->second);
            }
        for (const auto &wire : layout.wires) {
            const auto from = use(wire.from, "a wire"), to = use(wire.to, "a wire");
            walk.join(from, to);
            for (const auto &hole : {wire.from, wire.to})
                if (const auto digits = hole.find_last_not_of("0123456789"); hole[digits] == '+' || hole[digits] == '-')
                    EXPECT_TRUE(layout.rails.contains(hole.substr(0, digits + 1))) << hole << " is on a rail without a net";
        }
        // Each conductor carries one net ...
        std::map<std::string, std::string> carries;
        std::map<std::string, std::set<std::string>> spread;
        for (const auto &[place, net] : pins) {
            const auto at = walk.end(place);
            const auto [entry, fresh] = carries.emplace(at, net);
            EXPECT_EQ(entry->second, net) << "joined at " << place;
            spread[net].insert(at);
        }
        // ... and each net is on one conductor.
        std::size_t open = 0;
        for (const auto &[net, places] : spread)
            open += places.size() - 1;
        EXPECT_LE(open, unmade) << (parted ? "with parted rails" : "with whole rails");
        // The red line is the supply and the blue one the ground, and a rail that is named is wired to its net.
        for (const auto &[rail, net] : layout.rails) {
            EXPECT_EQ(role_of[net], rail.back() == '+' ? "supply" : "ground") << rail;
            const auto at = walk.end(conductor(layout, rail + "1", parted));
            EXPECT_EQ(at, walk.end(conductor(layout, rail + (layout.type == "breadboard-full" ? "50" : "25"), parted))) << rail << " is in two halves";
            if (unmade == 0 && carries.contains(at))
                EXPECT_EQ(carries[at], net) << rail;
            if (unmade == 0)
                EXPECT_TRUE(carries.contains(at)) << rail << " carries nothing";
        }
        for (const auto &[place, net] : carries)
            if (const auto at = place.find("rail"); at != std::string::npos && !net.starts_with("only "))
                EXPECT_EQ(role_of[net], place.find('+') != std::string::npos ? "supply" : "ground") << place;
        count = pins.size();
    }
    return count;
}

} // namespace breadboard_walk
