// What route assist did to a board, measured from what the view `board` shows, with distances and joins worked out in this file: neither
// the design check nor the router judges its own work.
#pragma once

#include "core/electronics/board.h"
#include "core/electronics/route_assist.h"
#include "core/json.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <numeric>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "board_work.h"

namespace route_work {

using board_work::Drawn;
using board_work::list;
using board_work::number;
using board_work::pad_of;
using board_work::text;
using commands::make;
using core::electronics::RouteSuggestion;
using json::Value;
using kernel::Point2;

inline constexpr double CLEARANCE = 0.4, WIDTH = 0.6;

// Copper as this file sees it: a line with round ends, or several.
struct Copper {
    std::string net, what;
    std::vector<Point2> line;
    double radius = 0;
    bool top = false, bottom = false;
};

inline double to_piece(Point2 p, Point2 a, Point2 b) {
    const double dx = b.x - a.x, dy = b.y - a.y, length = dx * dx + dy * dy;
    const double t = length > 0 ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / length, 0.0, 1.0) : 0;
    return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}

inline double side_of(Point2 a, Point2 b, Point2 p) { return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x); }

inline double between_pieces(Point2 a, Point2 b, Point2 c, Point2 d) {
    if (side_of(a, b, c) * side_of(a, b, d) < 0 && side_of(c, d, a) * side_of(c, d, b) < 0)
        return 0;
    return std::min({to_piece(a, c, d), to_piece(b, c, d), to_piece(c, a, b), to_piece(d, a, b)});
}

inline double between_lines(const std::vector<Point2> &one, const std::vector<Point2> &other) {
    double least = 1e9;
    for (std::size_t i = 0; i < std::max<std::size_t>(one.size(), 2) - 1; ++i)
        for (std::size_t j = 0; j < std::max<std::size_t>(other.size(), 2) - 1; ++j)
            least = std::min(least, between_pieces(one[i], one[std::min(i + 1, one.size() - 1)], other[j], other[std::min(j + 1, other.size() - 1)]));
    return least;
}

inline double gap(const Copper &one, const Copper &other) { return between_lines(one.line, other.line) - one.radius - other.radius; }

inline std::vector<Point2> places(const Value &value, const char *name) {
    std::vector<Point2> result;
    for (const auto &one : list(value, name)) {
        const auto &pair = *one.as<json::Array>();
        result.push_back({*pair[0].as<double>(), *pair[1].as<double>()});
    }
    return result;
}

inline std::vector<Copper> copper_of(const Value &board) {
    std::vector<Copper> result;
    for (const auto &part : list(board, "parts"))
        for (const auto &pad : list(part, "pads")) {
            const auto &shape = *pad.member("copper");
            auto line = places(shape, "points");
            EXPECT_EQ(line.size(), 1U) << "this file measures round pads only";
            result.push_back({text(pad, "net"), text(part, "part") + "." + text(pad, "pin"), line, number(shape, "radius"), true, true});
        }
    for (const auto &one : list(board, "traces"))
        result.push_back({text(one, "net"), text(one, "id"), places(one, "points"), number(one, "width") / 2, text(one, "layer") == "top", text(one, "layer") == "bottom"});
    for (const auto &one : list(board, "vias"))
        result.push_back({text(one, "net"), text(one, "id"), {{number(one, "x"), number(one, "y")}}, number(one, "size") / 2, true, true});
    for (const auto &one : list(board, "jumpers"))
        for (const auto &end : places(one, "points"))
            result.push_back({text(one, "net"), text(one, "id"), {end}, number(one, "size") / 2, true, true});
    return result;
}

inline bool meet(const Copper &one, const Copper &other) { return (one.top && other.top) || (one.bottom && other.bottom); }

// Where copper of two nets is closer than allowed, runs off a board of `width` x `height` or into an area that stays free.
inline std::vector<std::string> faults(const Value &board, double width, double height) {
    std::vector<std::string> result;
    const auto all = copper_of(board);
    for (std::size_t i = 0; i < all.size(); ++i)
        for (std::size_t j = i + 1; j < all.size(); ++j)
            if (all[i].net != all[j].net && meet(all[i], all[j]) && gap(all[i], all[j]) < CLEARANCE - 1e-6)
                result.push_back(all[i].what + " and " + all[j].what + ": " + std::to_string(gap(all[i], all[j])));
    for (const auto &one : all)
        for (const auto &place : one.line)
            if (std::abs(place.x) + one.radius > width / 2 + 1e-6 || std::abs(place.y) + one.radius > height / 2 + 1e-6)
                result.push_back(one.what + " is over the edge");
    for (const auto &area : list(board, "keep_outs")) {
        auto ring = places(area, "points");
        ring.push_back(ring.front());
        for (const auto &one : all)
            if (between_lines(one.line, ring) < one.radius - 1e-6)
                result.push_back(one.what + " is in " + text(area, "id"));
    }
    for (const auto &one : list(board, "traces"))
        if (number(one, "width") < WIDTH - 1e-9)
            result.push_back(text(one, "id") + " is too narrow");
    return result;
}

// For every net the groups of its pins that copper and the wires of jumpers join.
inline std::map<std::string, std::size_t> groups(const Value &board) {
    const auto all = copper_of(board);
    std::vector<std::size_t> root(all.size());
    std::iota(root.begin(), root.end(), 0U);
    const std::function<std::size_t(std::size_t)> find = [&](std::size_t i) { return root[i] == i ? i : root[i] = find(root[i]); };
    for (std::size_t i = 0; i < all.size(); ++i)
        for (std::size_t j = i + 1; j < all.size(); ++j)
            if (all[i].net == all[j].net && ((meet(all[i], all[j]) && gap(all[i], all[j]) <= 1e-6) || (all[i].what == all[j].what && all[i].what.starts_with("J"))))
                root[find(i)] = find(j);
    std::map<std::string, std::vector<std::size_t>> roots;
    for (std::size_t i = 0; i < all.size(); ++i)
        if (!all[i].net.empty() && all[i].what.find('.') != std::string::npos)
            roots[all[i].net].push_back(find(i));
    std::map<std::string, std::size_t> result;
    for (auto &[net, found] : roots) {
        std::sort(found.begin(), found.end());
        result[net] = static_cast<std::size_t>(std::unique(found.begin(), found.end()) - found.begin());
    }
    return result;
}

inline std::map<std::string, std::string> locked_items(const Value &board) {
    std::map<std::string, std::string> result;
    for (const char *kind : {"traces", "vias"})
        for (const auto &one : list(board, kind))
            if (*one.member("locked")->as<bool>())
                result[text(one, "id")] = json::write(one);
    return result;
}

struct Assisted : Drawn {
    using Drawn::Drawn;

    void connect(const std::string &from, const std::string &to) { good(make("connect_pins", R"({"from":")" + from + R"(","to":")" + to + "\"}")); }
    std::string net_of(const std::string &pin) const {
        const auto dot = pin.find('.');
        for (const auto &pad : list(shown(pin.substr(0, dot)), "pads"))
            if (text(pad, "pin") == pin.substr(dot + 1))
                return text(pad, "net");
        throw std::runtime_error("no pin " + pin);
    }
    Point2 at(const std::string &pin) const {
        const auto dot = pin.find('.');
        return pad_of(shown(pin.substr(0, dot)), pin.substr(dot + 1));
    }
    void unlock(const std::string &id) { put("lock_traces", R"("traces":[")" + id + R"("],"locked":false)"); }
    Value suggest(const std::string &net) const { return view("route_assist", net.empty() ? "" : R"("net":")" + net + "\""); }
    std::string apply(const Value &suggestion, const std::string &net) {
        return on("apply_routes", (net.empty() ? "" : R"("net":")" + net + "\",") + R"("change":)" + json::write(*suggestion.member("change")));
    }
    Value trace(const std::string &id) const {
        for (const auto &one : list(view("board"), "traces"))
            if (text(one, "id") == id)
                return one;
        throw std::runtime_error("no trace " + id);
    }
};

inline RouteSuggestion route(const core::Model &model, const std::string &net, const std::function<bool()> &stop = {}) {
    auto answer = core::electronics::route_net(model, *model.layouts.front(), net, stop);
    if (const auto *refused = std::get_if<core::Refusal>(&answer))
        throw std::runtime_error(refused->reason);
    return std::get<RouteSuggestion>(std::move(answer));
}

} // namespace route_work
