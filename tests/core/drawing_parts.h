// Parts that the tests of sheet dimensions draw, as commands, so that tests of the shell make the same ones.
#pragma once

#include "commands.h"

#include <cmath>
#include <cstddef>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

namespace drawings {

inline constexpr double INCH = 25.4;

/** `[x,y]`. */
inline std::string at(double x, double y) { return "[" + std::to_string(x) + "," + std::to_string(y) + "]"; }

/** A sketch `sketch-1` of a part `part-1` with a closed outline of `line-1`, `line-2`, ..., and rules. */
inline std::string outline(const std::vector<std::pair<double, double>> &corners, const std::string &rules = "", const std::string &more = "") {
    std::string lines;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto &from = corners[i], &to = corners[(i + 1) % corners.size()];
        lines += std::string(i ? "," : "") + R"({"id":"line-)" + std::to_string(i + 1) + R"(","kind":"line","start":)" +
                 at(from.first, from.second) + R"(,"end":)" + at(to.first, to.second) + "}";
    }
    return commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":"top","offset":0},"entities":[)" + lines + more +
                                            R"(],"constraints":[)" + rules + "]}");
}

/** The plate of R-DRW-004 TC-1: 60 x 40, 10 thick, a hole of 8, one corner rounded by 5 and one edge at 30 degrees to the base. */
inline std::vector<std::string> plate_with_slope() {
    const std::string region = "region(line-1,line-2,line-3,line-4,line-5)";
    return {commands::part("Plate"),
            outline({{0, 0}, {60, 0}, {60, 40}, {34.64101615137755, 40}, {0, 20}}),
            commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4+line-5"],"distance":10})"),
            commands::make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":8,"through":true,"face":)"
                                       R"({"feature":"extrude-1","path":"extrude-1/)" + region + R"(/end"},"positions":[{"x":45,"y":15}]})"),
            commands::make("add_fillet", R"({"part":"part-1","groups":[{"letter":"A","edges":[{"feature":"extrude-1","path":)"
                                         R"("extrude-1/line-2/side+extrude-1/line-3/side"}]}],"sizeA":5})")};
}

/** The plate of R-DRW-004 TC-2: a block of 60 x 40 x 10 with a hole of 8 through it. */
inline std::vector<std::string> plate_with_hole() {
    return {commands::part("Plate"), commands::extrude("part-1", 60, 40, 10),
            commands::make("add_hole", R"({"part":"part-1","kind":"simple","size":"custom","diameter":8,"through":true,"face":)"
                                       R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},)"
                                       R"("positions":[{"x":30,"y":20}]})")};
}

/** A rule of a sketch with a size. */
inline std::string size_rule(const std::string &id, const std::string &type, const std::string &refs, double value, bool driving = true) {
    return R"({"id":")" + id + R"(","type":")" + type + R"(","refs":[)" + refs + R"(],"value":)" + std::to_string(value) +
           (driving ? "}" : R"(,"driving":false})");
}

inline std::string ref(const std::string &entity) { return R"({"entity":")" + entity + "\"}"; }
inline std::string ref(const std::string &entity, const std::string &at) { return R"({"entity":")" + entity + R"(","at":")" + at + "\"}"; }

inline std::string circle(const std::string &id, double x, double y, double radius, bool construction = false) {
    return R"({"id":")" + id + R"(","kind":"circle","center":)" + at(x, y) + R"(,"radius":)" + std::to_string(radius) +
           (construction ? R"(,"construction":true})" : "}");
}

inline std::string add_sheet_of(const std::string &size, double scale, const std::string &views) {
    return commands::make("add_sheet", R"({"parts":["part-1"],"size":")" + size + R"(","projection":"third","layout":"plain","scale":)" +
                                 std::to_string(scale) + R"(,"views":[)" + views + "]}");
}
inline std::string view_at(const std::string &kind, double x, double y) {
    return R"({"kind":")" + kind + R"(","x":)" + std::to_string(x) + R"(,"y":)" + std::to_string(y) + "}";
}

/** The router table top of scenario S3 after its step 12: a plate of 20 x 14 x 3/4 in with two slots, an opening, a recess below
 * and four countersunk #10 holes. */
inline std::vector<std::string> router_table() {
    std::vector<std::string> work;
    work.push_back(commands::make("set_type", R"({"type":"woodworking","basedOn":"woodworking","toolSets":[]})"));
    work.push_back(commands::make("set_units", R"({"units":"in_fractions"})"));
    work.push_back(commands::part("Top"));
    const auto x = [](double inches) { return (inches - 10) * INCH; };
    const auto y = [](double inches) { return (inches - 7) * INCH; };
    work.push_back(outline({{x(0), y(0)}, {x(20), y(0)}, {x(20), y(14)}, {x(0), y(14)}},
                      size_rule("width", "length", ref("line-1"), 20 * INCH) + "," + size_rule("depth", "length", ref("line-2"), 14 * INCH)));
    work.push_back(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-1","regions":["line-1+line-2+line-3+line-4"],"distance":"3/4 in"})"));
    const auto cut = [&](const std::string &plane, double offset, const std::string &entities, const std::string &rules, const std::string &number,
                         const std::string &regions, const std::string &distance, bool reverse) {
        work.push_back(commands::make("add_sketch", R"({"part":"part-1","attachment":{"plane":")" + plane + R"(","offset":)" + std::to_string(offset) +
                                         R"(},"entities":[)" + entities + R"(],"constraints":[)" + rules + "]}"));
        work.push_back(commands::make("add_extrude", R"({"part":"part-1","sketch":"sketch-)" + number + R"(","regions":[)" + regions + R"(],"distance":")" +
                                          distance + R"(","operation":"cut","body":"extrude-1")" + (reverse ? R"(,"reverse":true})" : "}")));
    };
    // The slots run from front to back, their near sides 2 1/2 in from the left and right edges.
    std::string lines;
    int n = 0;
    for (const double left : {2.5, 16.75}) {
        const std::vector<std::pair<double, double>> c{{x(left), y(0)}, {x(left + 0.75), y(0)}, {x(left + 0.75), y(14)}, {x(left), y(14)}};
        for (std::size_t i = 0; i < 4; ++i) {
            const std::string comma = n ? "," : "";
            lines += comma + R"({"id":"line-)" + std::to_string(++n) + R"(","kind":"line","start":)" + at(c[i].first, c[i].second) +
                     R"(,"end":)" + at(c[(i + 1) % 4].first, c[(i + 1) % 4].second) + "}";
        }
    }
    lines += R"(,{"id":"point-1","kind":"point","position":)" + at(x(0), y(0)) + R"(},{"id":"point-2","kind":"point","position":)" + at(x(20), y(0)) + "}";
    cut("top", 0.75 * INCH, lines,
        size_rule("slot", "length", ref("line-1"), 0.75 * INCH) + "," + size_rule("slot2", "length", ref("line-5"), 0.75 * INCH) + "," +
            size_rule("left", "horizontal_distance", ref("point-1") + "," + ref("line-1", "start"), 2.5 * INCH) + "," +
            size_rule("right", "horizontal_distance", ref("line-5", "end") + "," + ref("point-2"), 2.5 * INCH),
        "2", R"("line-1+line-2+line-3+line-4","line-5+line-6+line-7+line-8")", "3/8 in", true);
    cut("top", 0.75 * INCH, circle("circle-1", 0, 0, 0.75 * INCH), size_rule("opening", "diameter", ref("circle-1"), 1.5 * INCH), "3",
        R"("circle-1")", "3/4 in", true);
    cut("top", 0, circle("circle-1", 0, 0, 3.5 * INCH), size_rule("recess", "diameter", ref("circle-1"), 7 * INCH), "4", R"("circle-1")", "3/8 in", false);
    // The face of the holes has its own axes, from the corner of the block: ask for places from the middle of the opening.
    std::string positions;
    for (int i = 0; i < 4; ++i) {
        const double turn = (45 + 90 * i) * std::numbers::pi / 180, reach = 2.75 * INCH;
        positions += std::string(i ? "," : "") + R"({"x":)" + std::to_string(reach * std::cos(turn)) + R"(,"y":)" + std::to_string(reach * std::sin(turn)) + "}";
    }
    work.push_back(commands::make("add_hole", R"({"part":"part-1","kind":"countersink","size":"#10","through":true,"face":)"
                               R"({"feature":"extrude-1","path":"extrude-1/region(line-1,line-2,line-3,line-4)/end"},"positions":[)" + positions + "]}"));
    return work;
}

} // namespace drawings
