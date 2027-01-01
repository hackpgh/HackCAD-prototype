// A project with a milled board, for tests of what is on it.
#pragma once

#include "core/electronics/boards.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/json.h"
#include "core/modules.h"
#include "core/schema.h"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "commands.h"
#include "library/insert_work.h"

namespace board_work {

using commands::make;
using core::electronics::Layout;
using json::Value;

inline double number(const Value &value, const char *name) { return *value.member(name)->as<double>(); }
inline std::string text(const Value &value, const char *name) { return *value.member(name)->as<std::string>(); }
inline json::Array list(const Value &value, const char *name) { return *value.member(name)->as<json::Array>(); }

// A project whose first layout, layout-1, is a milled board.
struct Boarded : insert_work::Work {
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
        for (const auto &[known, read] : core::apart_views())
            if (known == name) {
                EXPECT_EQ(schema::check(args, *schema::definition("query:" + name)).value_or(""), "") << more;
                auto answer = read(model(), args, {});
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

// One with a board that is empty; its solid is board-1.
struct Drawn : Boarded {
    explicit Drawn(const std::string &more = R"("width":80,"height":60)") { good(make("add_layout", R"({"type":"milled",)" + more + "}")); }
};

// The middle of a pad: of the points of its core.
inline kernel::Point2 middle(const Value &pad) {
    kernel::Point2 sum{0, 0};
    const auto &points = *pad.member("copper")->member("points")->as<json::Array>();
    for (const auto &point : points) {
        sum.x += *(*point.as<json::Array>())[0].as<double>() / double(points.size());
        sum.y += *(*point.as<json::Array>())[1].as<double>() / double(points.size());
    }
    return sum;
}

inline kernel::Point2 pad_of(const Value &part, const std::string &pin) {
    for (const auto &pad : list(part, "pads"))
        if (text(pad, "pin") == pin)
            return middle(pad);
    throw std::runtime_error("no pad " + pin);
}

inline std::string points(const std::vector<kernel::Point2> &all) {
    std::string result;
    for (const auto &one : all)
        result += (result.empty() ? "[" : ",[") + std::to_string(one.x) + "," + std::to_string(one.y) + "]";
    return R"("points":[)" + result + "]";
}

} // namespace board_work
