// A board that is drawn in the project and milled from there, for the tests of R-ELEC-016 and R-CAM-038.
#pragma once

#include "../board_work.h"
#include "../commands.h"
#include "../night_light.h"
#include "board_milling_work.h"
#include "core/electronics/boards.h"

#include <array>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace project_board_work {

using namespace board_milling_work;
using kernel::Point2;

/** Drills for every hole of the boards here, a fine pointed bit and a small mill. */
inline std::vector<cam::Bit> project_bits() {
    auto bits = board_bits();
    for (const double size : {0.8, 1.2, 2.0, 3.2})
        bits.push_back(drill(size));
    return bits;
}

/** A project whose layout-1 is a milled board and whose body of it is board-1, with machining. */
struct ProjectBoard : BoardMill {
    explicit ProjectBoard(const std::string &more) {
        bits = project_bits();
        act("add_layout", R"("type":"milled",)" + more);
    }
    std::string asked(const std::string &type, const std::string &args) { return params_fixtures::refusal(*this, commands::make(type, "{" + args + "}")); }
    void act(const std::string &type, const std::string &args) { EXPECT_EQ(asked(type, args), "") << type << " " << args; }
    void put(const std::string &type, const std::string &args) { act(type, R"("layout":"layout-1",)" + args); }
    void part(const std::string &named, double x, double y, const std::string &more = "") {
        const bool listed = core::electronics::part_named(*model().netlist, named) != nullptr;
        put("place_on_board", std::string(listed ? "\"part\"" : "\"library\"") + ":\"" + named + R"(","x":)" + std::to_string(x) + R"(,"y":)" + std::to_string(y) + (more.empty() ? "" : "," + more));
    }
    void trace(const std::string &layer, const std::vector<Point2> &points, const std::string &more = "") {
        put("add_trace", R"("layer":")" + layer + "\"," + board_work::points(points) + (more.empty() ? "" : "," + more));
    }
    /** Gives the board the outline of a sketch of rectangles, each as left, front, right and back; those after the first are cut out. */
    void outline(const std::vector<std::array<double, 4>> &boxes, const std::string &copper = "1") {
        act("create_part", R"("name":"Outline")");
        const auto point = [](Point2 p) { return "[" + std::to_string(p.x) + "," + std::to_string(p.y) + "]"; };
        std::string lines;
        int number = 0;
        for (const auto &box : boxes) {
            const std::array<Point2, 4> corners{{{box[0], box[1]}, {box[2], box[1]}, {box[2], box[3]}, {box[0], box[3]}}};
            for (std::size_t i = 0; i < 4; ++i)
                lines += (lines.empty() ? "" : ",") + std::string(R"({"id":"line-)") + std::to_string(++number) + R"(","kind":"line","start":)" + point(corners[i]) + R"(,"end":)" + point(corners[(i + 1) % 4]) + "}";
        }
        act("add_sketch", R"("part":")" + model().parts.back()->id + R"(","constraints":[],"entities":[)" + lines + "]");
        put("set_board", R"("copper":)" + copper + R"(,"sketch":")" + model().parts.back()->features.back()->id + "\"");
    }
    /** A via in the net of a pin that waits for a connection. */
    void via(const std::string &pin, Point2 at) {
        for (const auto &one : board_work::list(board("board_check"), "unrouted"))
            if (json::write(one).find(pin) != std::string::npos)
                return put("add_via", "\"x\":" + std::to_string(at.x) + ",\"y\":" + std::to_string(at.y) + R"(,"net":")" + board_work::text(one, "net") + "\"");
        FAIL() << "nothing is open at " << pin;
    }
    const core::Model &model() const { return *document().snapshot(); }

    /** A view of an electronics layout. */
    json::Value board(const std::string &name, const std::string &more = "") const {
        const auto args = *json::parse(R"({"layout":"layout-1")" + (more.empty() ? "" : "," + more) + "}");
        for (const auto &[known, read] : core::apart_views())
            if (known == name)
                return read(model(), args, {});
        throw std::runtime_error("no view " + name);
    }
    Point2 pad(const std::string &part, const std::string &pin) const {
        for (const auto &one : board_work::list(board("board"), "parts"))
            if (board_work::text(one, "part") == part)
                return board_work::pad_of(one, pin);
        throw std::runtime_error("no part " + part);
    }
    /** Makes the connections that are open, net by net, as Assist does. */
    void route() {
        std::set<std::string> nets;
        for (const auto &one : board_work::list(board("board_check"), "unrouted"))
            nets.insert(board_work::text(one, "net"));
        for (const auto &net : nets) {
            const auto named = "\"net\":\"" + net + "\"";
            const auto found = board("route_assist", named);
            put("apply_routes", named + R"(,"change":)" + json::write(*found.member("change")));
        }
    }

    /** Mill this board; empty when it went well. */
    std::string mill_board(json::Object more = {}, json::Object job = {}) {
        more.insert_or_assign("layout", text("layout-1"));
        return refused("mill_board", with_job(std::move(more), bits, std::move(job)));
    }
    /** Update job; empty when it went well. */
    std::string update(json::Object more = {}) {
        more.merge(json::Object{{"job", text(job().id)}, {"bits", {json_of(bits)}}});
        return refused("update_board_job", std::move(more));
    }
    json::Value state(const std::vector<cam::Machine> &machines = {known_machine()}) const {
        json::Array files;
        for (const auto &one : machines)
            files.push_back(cam::to_json(one));
        return view("mill_board", {json::Object{{"layout", text("layout-1")}, {"machines", {std::move(files)}}}});
    }
    std::string told(const std::string &name) const {
        const auto all = state();
        const auto *value = all.member(name);
        return value ? *value->as<std::string>() : "";
    }
};

/** The standard test circuit on a board of 70 x 50 with its copper on the bottom. */
struct NightLight : ProjectBoard {
    explicit NightLight(bool routed = true, const std::string &more = R"("width":70,"height":50,"copper":1)") : ProjectBoard(more) {
        for (const auto &command : night_light::circuit())
            EXPECT_EQ(params_fixtures::refusal(*this, command), "");
        part("U1", 0, 12, R"("rotation":90)");
        part("R1", -25, -8);
        part("R2", -10, -8);
        part("D1", 5, -8);
        part("S1", 18, -10);
        part("LDR1", -20, -18);
        if (routed)
            route();
    }
};

/** Where an operation drills, in the coordinates of its setup. */
inline std::vector<Spot> bored_at(const cam::PlannedSetup &setup, const std::string &name) {
    std::vector<Spot> result;
    for (const auto &one : setup.operations)
        if (one.name.find(name) != std::string::npos)
            for (const auto &path : one.path.paths)
                for (const auto &move : path->moves)
                    if (move.z < -1 && (result.empty() || std::hypot(result.back().x - move.to.x, result.back().y - move.to.y) > 0.01))
                        result.push_back({move.to.x, move.to.y});
    return result;
}

} // namespace project_board_work
