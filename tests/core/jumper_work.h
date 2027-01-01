// The night light on a board of 70 x 50 mm with copper on the bottom only, where the trace of D2 runs from edge to edge between the
// two pins of LDR1 and shuts 5V off: nine of ten connections are made (R-ELEC-018 V1).
#pragma once

#include "night_light.h"
#include "route_work.h"

#include <algorithm>
#include <set>
#include <string>
#include <vector>

namespace jumper_work {

using namespace route_work;

/** The command that puts what the view `jumper_plan` found on the board. */
inline std::string make_of(Drawn &work, const Value &plan, const std::string &more = "") {
    return work.on("make_jumper", more + R"("jumper":)" + json::write(*plan.member("jumper")) + R"(,"change":)" + json::write(*plan.member("change")));
}

struct Cut : Assisted {
    explicit Cut(bool others = true) : Assisted(R"("width":70,"height":50,"copper":1)") {
        for (const auto &command : night_light::circuit())
            good(command);
        part("U1", 0, 12, R"("rotation":90)");
        part("R1", -12, -1);
        part("D1", 1, -1);
        part("R2", -5, -8);
        part("S1", 30.9, -9, R"("rotation":180)");
        part("LDR1", -10, -14, R"("rotation":90)");
        const auto from = at("U1.D2"), to = at("S1.1");
        put("add_trace", R"("layer":"bottom",)" + board_work::points({from, {from.x, 22.8}, {-34.4, 22.8}, {-34.4, -14}, {to.x, -14}, to}));
        std::set<std::string> nets;
        for (const auto &one : list(view("board_check"), "unrouted"))
            nets.insert(text(one, "net"));
        for (const auto &net : nets)
            if (others && net != "net-1")
                EXPECT_EQ(apply(suggest(net), net), "ok");
    }

    std::size_t open() const { return list(view("board_check"), "unrouted").size(); }
    json::Array jumpers() const { return list(view("board"), "jumpers"); }
    Value plan(const std::string &args = R"("from":"U1.5V","to":"LDR1.1")") const { return view("jumper_plan", args); }
    std::string make_of(const Value &plan, const std::string &more = "") { return jumper_work::make_of(*this, plan, more); }
    /** J1 in the connection that is open. */
    void jump() {
        const auto found = plan();
        ASSERT_EQ(text(found, "problem"), "");
        EXPECT_EQ(make_of(found), "ok");
    }
    std::string d2() const {
        for (const auto &one : list(view("board"), "traces"))
            if (text(one, "net") == "net-2")
                return text(one, "id");
        return "";
    }
};

} // namespace jumper_work
