// The models of the corpus. To add one: write a function from its sizes to its steps, with the place of everything that a
// step picks stated as geometry from the sizes, and list edits of the sizes. A naming fault that is fixed adds its model.
// Then run naming_tests and copy corpus-report.txt over accepted.txt, after reading what has changed.
#include "corpus.h"

#include "core/naming/names.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace corpus {
namespace {

using steps::cap;
using steps::circle;
using steps::edge;
using steps::face;
using steps::outline;
using steps::picking;
using steps::rectangle;
using steps::rounded;

std::string side(const std::string &step, const std::string &line) { return step + "/" + line + "/side"; }

/** The region of steps::rounded(). */
std::string rounded_cap(int number, const char *end) {
    return "extrude-" + std::to_string(number) + "/region(arc-1,arc-2,arc-3,arc-4,line-1,line-2,line-3,line-4)/" + end;
}

eval::Step suppressed(eval::Step step, double yes) {
    step.suppressed = yes != 0;
    return step;
}

/** An outline with one line drawn anew, under another ID; the region keeps the name that was picked (R-HIST-005 TC-3). */
eval::Step redrawn(eval::Step step, const std::string &line, double yes) {
    auto &text = step.references.at("outline-0");
    if (yes != 0)
        text.replace(text.find(line + " "), line.size(), "line-9");
    return step;
}

/** The edges of a rounded outline at a height, and where they are: the four lines, and the arcs by their centres. */
void pick_round(Step &step, const std::string &extrude, const std::string &cap, double x, double y, double w, double d, double r, double z,
                int first = 1) {
    const double off = r * (1 - 2 / std::acos(-1.0)); // the centre of mass of a quarter circle
    const std::pair<double, double> lines[] = {{x + w / 2, y}, {x + w, y + d / 2}, {x + w / 2, y + d}, {x, y + d / 2}};
    const std::pair<double, double> arcs[] = {{x + w - off, y + off}, {x + w - off, y + d - off}, {x + off, y + d - off}, {x + off, y + off}};
    for (int i = 0; i < 4; ++i) {
        const auto id = std::to_string(first + i);
        step.step.picks.push_back(edge(cap, side(extrude, "line-" + id)));
        step.places.push_back({"line", i % 2 == 0 ? 'x' : 'y', lines[i].first, lines[i].second, z});
        step.step.picks.push_back(edge(cap, side(extrude, "arc-" + id)));
        step.places.push_back({"circle", 'z', arcs[i].first, arcs[i].second, z});
    }
}

/** steps::rounded() with line-11, arc-11 and so on, for the inside of a ring. */
std::vector<steps::Corner> inner(std::vector<steps::Corner> corners) {
    for (auto &corner : corners)
        corner.id.insert(corner.id.size() - 1, "1");
    return corners;
}

std::vector<Step> plate(const Sizes &v) {
    const double w = v.at("w"), d = v.at("d"), t = v.at("t");
    const auto top = cap("extrude-1", "end");
    eval::Step base{"extrude-1", "Extrude 1", "extrude", {{"width", w}, {"depth", d}, {"distance", t}}, {}};
    std::vector<Step> all{{base}};
    if (v.at("slot") > 0)
        all.push_back({outline(5, rectangle(v.at("slot"), -5, 10, d + 10), t / 2, t, "cut")});
    if (v.at("side") > 0)
        all.push_back({outline(6, rectangle(w, 0, v.at("side"), d - 10), 0, t, "join")});
    Step round{suppressed(picking("fillet", 2, {edge(top, side("extrude-1", "line-3"))}, v.at("r")), v.at("no_fillet")),
               {{"line", 'x', {}, d, t}}};
    Step sketch{picking("user", 3, {face(top)}), {{"flat", 'z', {}, {}, t}}};
    Step hole{suppressed(steps::hole(4, 20, 15, t, v.at("bore"), t / 2), v.at("no_hole"))};
    Step rim{suppressed(picking("chamfer", 7, {edge(top, "hole-4/point-1/bore")}, v.at("bevel")), v.at("no_rim")), {{"circle", 'z', 20, 15, t}}};
    if (v.at("no_hole") != 0)
        rim.places = {{""}};
    Step bottom{picking("user", 8, {edge(cap("extrude-1", "start"), side("extrude-1", "line-1")), face("hole-4/point-1/bottom")}),
                {{"line", 'x', {}, 0, 0}, {"flat", 'z', 20, 15, t / 2}}};
    if (v.at("hole_first") != 0)
        all.insert(all.end(), {hole, rim, round, sketch, bottom});
    else
        all.insert(all.end(), {round, sketch, hole, rim, bottom});
    return all;
}

std::vector<Step> bracket(const Sizes &v) {
    const double w = v.at("w"), d = v.at("d"), t = v.at("t"), h = v.at("h"), wall = v.at("wall");
    const auto top = cap("extrude-1", "end");
    const double left = v.at("slot") > 0 ? 0 : 1;
    std::vector<Step> all{
        {redrawn(outline(1, rectangle(0, 0, w, d), 0, t), "line-1", v.at("redraw"))},
        {outline(2, rectangle(0, d - wall, w, wall), 0, h, "join")},
        {picking("fillet", 3, {edge(top, side("extrude-2", "line-1"))}, v.at("r")), {{"line", 'x', {}, d - wall, t}}},
        {steps::hole(4, 15, 12, t, 3, t)},
        {steps::hole(5, w - 15, 12, t, 3, t)},
    };
    Step rims{picking("chamfer", 6, {edge(top, "hole-4/point-1/bore"), edge(top, "hole-5/point-1/bore")}, 0.5),
              {{"circle", 'z', 15, 12, t}, {"circle", 'z', w - 15, 12, t}}};
    Step front{picking("user", 7, {edge(top, side("extrude-1", "line-1")), face(side("extrude-2", "line-1")), face(side("extrude-2", "line-3"))}),
               {{"line", 'x', {}, 0, t}, {"flat", 'y', {}, d - wall, {}}, {"flat", 'y', {}, d, {}}}};
    if (v.at("rims_last") != 0)
        all.insert(all.end(), {front, rims});
    else
        all.insert(all.end(), {rims, front});
    if (left == 0)
        all.insert(all.begin() + 3, {outline(8, rectangle(v.at("slot"), -5, 6, d - wall - v.at("r") + 4), -1, t + 2, "cut")});
    return all;
}

/** A Gridfinity bin of units_x by units_y cells, and units_h times 7 mm high. */
std::vector<Step> bin(const Sizes &v) {
    const double grid = v.at("grid"), wall = v.at("wall"), r = v.at("r_cell"), gap = 0.25;
    const double w = v.at("units_x") * grid - 2 * gap, d = v.at("units_y") * grid - 2 * gap, top = v.at("units_h") * 7, lip = 4.4;
    const double x = gap + wall, iw = w - 2 * wall, id = d - 2 * wall, ir = r - wall;
    Step foot{picking("chamfer", 2, {}, 0.8)};
    pick_round(foot, "extrude-1", rounded_cap(1, "start"), gap, gap, grid - 2 * gap, grid - 2 * gap, r, 0);
    Step floor{picking("fillet", 6, {}, 0.5)};
    pick_round(floor, "extrude-5", rounded_cap(5, "start"), x, x, iw, id, ir, 7);
    Step rim{suppressed(picking("chamfer", 8, {}, 0.4), v.at("no_bevel"))};
    pick_round(rim, "extrude-7", rounded_cap(7, "end"), x, x, iw, id, ir, top + lip, 11);
    Step chosen{picking("user", 9, {face(rounded_cap(7, "end"))}), {{"flat", 'z', {}, {}, top + lip}}};
    pick_round(chosen, "extrude-7", rounded_cap(7, "end"), gap, gap, w, d, r, top + lip);
    const Step ring{outline(7, rounded(gap, gap, w, d, r), top, lip, "join", {inner(rounded(x, x, iw, id, ir))})};
    std::vector<Step> all{{outline(1, rounded(gap, gap, grid - 2 * gap, grid - 2 * gap, r), 0, 5)},
                          foot,
                          {steps::pattern(3, v.at("units_x"), v.at("units_y"), grid, grid)},
                          {outline(4, rounded(gap, gap, w, d, r), 5, top - 5, "join")},
                          {outline(5, rounded(x, x, iw, id, ir), 7, top - 6, "cut")}};
    if (v.at("lip_first") != 0)
        all.insert(all.end(), {ring, floor});
    else
        all.insert(all.end(), {floor, ring});
    all.insert(all.end(), {rim, chosen});
    return all;
}

std::vector<Step> phone_stand(const Sizes &v) {
    const double w = v.at("w"), d = v.at("d"), t = v.at("t"), h = v.at("h"), at = v.at("back");
    const auto top = cap("extrude-1", "end");
    std::vector<Step> all{
        {redrawn(outline(1, rectangle(0, 0, w, d), 0, t), "line-4", v.at("redraw"))},
        {outline(2, rectangle(0, at, w, 8), t, h, "join")},
        {outline(3, rectangle(0, 10, w, 5), t, v.at("edge"), "join")},
    };
    const Step rest{picking("fillet", 4, {edge(cap("extrude-2", "end"), side("extrude-2", "line-1"))}, 2), {{"line", 'x', {}, at, t + h}}};
    const Step front{picking("chamfer", 5, {edge(top, side("extrude-1", "line-1")), edge(top, side("extrude-1", "line-3"))}, v.at("bevel")),
                     {{"line", 'x', {}, 0, t}, {"line", 'x', {}, d, t}}};
    const Step chosen{picking("user", 6, {face(cap("extrude-3", "end")), edge(top, side("extrude-3", "line-3")),
                                          steps::corner(cap("extrude-1", "start"), side("extrude-1", "line-2"), side("extrude-1", "line-3"))}),
                      {{"flat", 'z', {}, {}, t + v.at("edge")}, {"line", 'x', {}, 15, t}, {"point", 0, w, d, 0}}};
    if (v.at("front_first") != 0)
        all.insert(all.end(), {front, rest, chosen});
    else
        all.insert(all.end(), {rest, front, chosen});
    if (v.at("cable") > 0) // through the edge in front and into the base
        all.insert(all.begin() + 3, {outline(7, rectangle(w / 2 - 6, 5, 12, 15), t - 1, 100, "cut")});
    return all;
}

/** A board with dadoes for two shelves; the front edge is eased. */
std::vector<Step> shelf(const Sizes &v) {
    const double w = v.at("w"), d = v.at("d"), t = v.at("t");
    const auto top = cap("extrude-1", "end");
    const auto dado = [&](int number, double x, double off) {
        return Step{suppressed(outline(number, rectangle(x, -1, v.at("dado"), d + 2), t - 6, 10, "cut"), off)};
    };
    const auto first = dado(2, w / 3, 0), second = dado(3, 2 * w / 3, v.at("no_second"));
    std::vector<Step> all{{{"extrude-1", "Extrude 1", "extrude", {{"width", w}, {"depth", d}, {"distance", t}}, {}}}};
    if (v.at("second_first") != 0)
        all.insert(all.end(), {second, first});
    else
        all.insert(all.end(), {first, second});
    if (v.at("third") != 0)
        all.push_back(dado(6, w / 6, 0));
    if (v.at("wider") > 0) // a strip glued on in front of the end: the top goes on
        all.push_back({outline(7, rectangle(w, 0, v.at("wider"), d), 0, t, "join")});
    all.push_back({picking("chamfer", 4, {edge(top, side("extrude-1", "line-1"))}, v.at("bevel")), {{"line", 'x', {}, 0, t}}});
    all.push_back({picking("user", 5, {face(top), face(cap("extrude-2", "start")), face(side("extrude-2", "line-2"))}),
                   {{"flat", 'z', {}, {}, t}, {"flat", 'z', w / 3 + v.at("dado") / 2, {}, t - 6}, {"flat", 'x', w / 3 + v.at("dado"), {}, {}}}});
    return all;
}

/** The lower half of a case for a small board: a box, four posts with holes, and an opening for the cable. */
std::vector<Step> board_case(const Sizes &v) {
    const double w = v.at("w"), d = v.at("d"), h = v.at("h"), wall = 2, r = 4;
    const auto rim = rounded_cap(1, "end");
    std::vector<Step> all{{outline(1, rounded(0, 0, w, d, r), 0, h)},
                          {outline(2, rounded(wall, wall, w - 2 * wall, d - 2 * wall, r - wall), wall, h, "cut")}};
    const std::pair<double, double> posts[] = {{7, 7}, {w - 7, 7}, {w - 7, d - 7}, {7, d - 7}};
    for (int i = 0; i < 4; ++i) {
        all.push_back({outline(3 + i, circle(posts[i].first, posts[i].second, 3), wall, v.at("post"), "join")});
        all.push_back({suppressed(steps::hole(13 + i, posts[i].first, posts[i].second, wall + v.at("post"), v.at("screw"), 4),
                                  i == 3 ? v.at("no_hole") : 0)});
    }
    const Step opening{outline(7, rectangle(w / 2 - 5, -1, 10, 4), 10, h, "cut")};
    Step chosen{picking("user", 8, {face(rim), face("extrude-4/region(circle-1)/end"),
                                    edge("extrude-5/region(circle-1)/end", side("extrude-5", "circle-1"))}),
                {{"flat", 'z', {}, {}, h}, {"flat", 'z', w - 7, 7, wall + v.at("post")}, {"circle", 'z', w - 7, d - 7, wall + v.at("post"), 6 * std::acos(-1.0)}}};
    if (v.at("opening_first") != 0)
        all.insert(all.begin() + 2, opening);
    else
        all.push_back(opening);
    if (v.at("second") != 0)
        all.push_back({outline(9, rectangle(w / 2 - 5, d - 3, 10, 4), 10, h, "cut")});
    all.push_back(chosen);
    return all;
}

/** Blocks with a hole each, side by side: their tops and fronts become one face. */
std::vector<Step> row_of_blocks(const Sizes &v) {
    const double a = 20, n = v.at("n"), dx = v.at("dx");
    const auto top = cap("extrude-1", "end"), second = "pattern-4/2,1/" + top;
    Step bevel{suppressed(picking("chamfer", 3, {edge(top, "hole-2/point-1/bore")}, 0.5), v.at("no_bevel")), {{"circle", 'z', a / 2, a / 2, 10}}};
    const Step copies{suppressed(steps::pattern(4, n, 1, dx, 0), v.at("no_copies"))};
    std::vector<Step> all{{outline(1, rectangle(0, 0, a, a), 0, 10)}, {steps::hole(2, a / 2, a / 2, 10, v.at("bore"), 6)}};
    if (v.at("bevel_last") != 0)
        all.insert(all.end(), {copies, bevel});
    else
        all.insert(all.end(), {bevel, copies});
    if (v.at("slot") != 0)
        all.push_back({outline(5, rectangle(-1, 3, n * dx + 2, 2), 8, 5, "cut")});
    all.push_back({picking("fillet", 6, {edge(top, side("extrude-1", "line-3"))}, 1), {{"line", 'x', {}, a, 10}}});
    all.back().places[0].x = dx > a ? std::optional(a / 2) : std::nullopt;
    if (v.at("no_copies") == 0) {
        all.push_back({picking("user", 7, {face("pattern-4/2,1/hole-2/point-1/bottom")}), {{"flat", 'z', dx + a / 2, a / 2, 4}}});
        if (v.at("slot") != 0) // a second step that needs the top of the copy, in two pieces
            all.push_back({picking("user", 8, {face(second)}), {{"flat", 'z', {}, {}, 10}}});
    }
    return all;
}

/** A step of #30 with one piece of its profile drawn again under another ID; the region keeps the name that was chosen. */
eval::Step redrawn_in(eval::Step step, const std::string &reference, const std::string &line, double yes) {
    auto &text = step.references.at(reference);
    const auto id = R"("id":")" + line + "\"";
    if (yes != 0)
        text.replace(text.find(id), id.size(), R"("id":"line-9")");
    return step;
}

/** A knob turned from a rectangle on the front plane, with a groove turned into its side, a hole in its top and a bevel. */
std::vector<Step> knob(const Sizes &v) {
    const double r = v.at("r"), h = v.at("h");
    const auto top = side("revolve-1", "line-3");
    const Step groove{suppressed(steps::revolve(2, rectangle(r - 1, h / 2 - 1, 2, 2), 360, "cut"), v.at("no_groove"))};
    const std::vector<Step> drilled{{steps::hole(3, 0, 0, h, 2, h / 2)}, {picking("chamfer", 4, {edge(top, "hole-3/point-1/bore")}, 0.5), {{"circle", 'z', 0, 0, h, 4 * std::acos(-1.0)}}}};
    std::vector<Step> all{{redrawn_in(steps::revolve(1, rectangle(0, 0, r, h), 360), "regions", "line-1", v.at("redraw"))}};
    if (v.at("groove_last") != 0) {
        all.insert(all.end(), drilled.begin(), drilled.end());
        all.push_back(groove);
    } else {
        all.push_back(groove);
        all.insert(all.end(), drilled.begin(), drilled.end());
    }
    if (v.at("slot") > 0) // across the top, beside the hole
        all.push_back({outline(6, rectangle(-r - 1, r / 2, 2 * r + 2, 2), h - 2, 10, "cut")});
    if (v.at("block") > 0) // as high as the top, beside it
        all.push_back({outline(7, rectangle(0, -5, r + v.at("block"), 10), h - 2, 2, "join")});
    const bool whole = v.at("slot") == 0 && v.at("block") == 0;
    Step chosen{picking("user", 5, {face(top), face(side("revolve-1", "line-1")), face(side("revolve-2", "line-4"))}),
                {{"flat", 'z', whole ? std::optional(0.0) : std::nullopt, whole ? std::optional(0.0) : std::nullopt, h},
                 {"flat", 'z', 0, 0, 0},
                 {"cylinder", 'z', 0, 0, h / 2}}};
    if (v.at("no_groove") != 0)
        chosen.places[2] = {""};
    all.push_back(chosen);
    return all;
}

/** A rail of round bar swept along a line and a quarter arc, half sunk into a plate, and a hole in the plate. */
std::vector<Step> rail(const Sizes &v) {
    const double t = 10, d = v.at("d"), length = v.at("length"), r = 10;
    const double end_x = 10 + length + r, end_y = 20 + r;
    const std::vector<steps::Corner> path{{"line-1", 10, 20}, {"arc-1", 10 + length, 20, {10 + length + r * std::sqrt(0.5), 20 + r * (1 - std::sqrt(0.5))}},
                                          {"", end_x, end_y}};
    const Step bar{suppressed(redrawn_in(steps::sweep(2, d, path, t, "join"), "path", "line-1", v.at("redraw")), v.at("no_bar"))};
    const Step hole{steps::hole(3, 75, 5, t, 2, t)};
    std::vector<Step> all{{outline(1, rectangle(0, 0, 80, 40), 0, t)}};
    if (v.at("hole_first") != 0)
        all.insert(all.end(), {hole, bar});
    else
        all.insert(all.end(), {bar, hole});
    if (v.at("slot") > 0) // along the bar at its start, through the end face
        all.push_back({outline(4, rectangle(5, 20 - 0.5, 10, 1), t - 0.5, 10, "cut")});
    if (v.at("block") > 0) // a block whose front is the end face of the bar
        all.push_back({outline(5, rectangle(end_x - 10, end_y - 5, 20, 5), t, d, "join")});
    Step chosen{picking("user", 6, {face(cap("extrude-1", "end")), face("sweep-2/round/start"), face("sweep-2/round/end")}),
                {{"flat", 'z', {}, {}, t},
                 {"flat", 'x', 10, v.at("slot") > 0 ? std::nullopt : std::optional(20.0)},
                 {"flat", 'y', v.at("block") > 0 ? std::nullopt : std::optional(end_x), end_y}}};
    if (v.at("no_bar") != 0)
        chosen.places[1] = chosen.places[2] = {""};
    all.push_back(chosen);
    return all;
}

/** A spout lofted from a square on a plate to a circle above it, with a hole into its top and one in the plate. */
std::vector<Step> spout(const Sizes &v) {
    const double a = v.at("a"), h = v.at("h");
    const auto square = rectangle(-a / 2, -a / 2, a, a);
    const auto end = "loft-2/" + naming::region({"line-1", "line-2", "line-3", "line-4"}) + "/end";
    const Step lofted{suppressed(redrawn_in(steps::loft(2, {{square, 0}, {steps::circle(0, 0, a / 2), h}}, "join"), "profile-1", "line-3", v.at("redraw")),
                                 v.at("no_loft"))};
    const Step corner{steps::hole(3, 20, 20, 0, 2, 5)};
    std::vector<Step> all{{outline(1, rectangle(-30, -30, 60, 60), -5, 5)}};
    if (v.at("hole_first") != 0)
        all.insert(all.end(), {corner, lofted});
    else
        all.insert(all.end(), {lofted, corner});
    if (v.at("slot") > 0) // across the top
        all.push_back({outline(4, rectangle(-a, -1, 2 * a, 2), h - 2, 10, "cut")});
    if (v.at("block") > 0) // as high as the top, beside it
        all.push_back({outline(5, rectangle(0, -2, a / 2 + v.at("block"), 4), h - 2, 2, "join")});
    const bool whole = v.at("slot") == 0 && v.at("block") == 0;
    // the plate's top by its height only: the hole in its corner moves its centre a little
    Step chosen{picking("user", 7, {face(cap("extrude-1", "end")), face(end)}),
                {{"flat", 'z', std::nullopt, std::nullopt, 0}, {"flat", 'z', whole ? std::optional(0.0) : std::nullopt, whole ? std::optional(0.0) : std::nullopt, h}}};
    if (v.at("no_loft") != 0)
        chosen.places[1] = {""};
    all.push_back(chosen);
    return all;
}

} // namespace

std::vector<Model> models() {
    return {
        {"plate",
         {{"w", 80}, {"d", 40}, {"t", 10}, {"r", 2}, {"bore", 3}, {"bevel", 0.5}, {"slot", 0}, {"side", 0}, {"hole_first", 0},
          {"no_fillet", 0}, {"no_hole", 0}, {"no_rim", 0}},
         &plate,
         {{Kind::resize, "extrude", "width 80 to 120", {{"w", 120}}},
          {Kind::resize, "extrude", "depth 40 to 70", {{"d", 70}}},
          {Kind::resize, "extrude", "thickness 10 to 25", {{"t", 25}}},
          {Kind::divide, "extrude", "a slot from front to back", {{"slot", 40}}},
          {Kind::merge, "extrude", "a block beside it, as high", {{"side", 20}}},
          {Kind::resize, "fillet", "radius 2 to 4", {{"r", 4}}},
          {Kind::divide, "fillet", "a slot through the round edge", {{"slot", 60}}},
          {Kind::reorder, "fillet", "the hole before the fillet", {{"hole_first", 1}}},
          {Kind::suppress, "fillet", "no round edge", {{"no_fillet", 1}}},
          {Kind::resize, "hole", "radius 3 to 5", {{"bore", 5}}},
          {Kind::reorder, "hole", "the hole before the fillet, and wider", {{"hole_first", 1}, {"bore", 4}}},
          {Kind::suppress, "hole", "no hole", {{"no_hole", 1}}},
          {Kind::resize, "chamfer", "size 0.5 to 1.5", {{"bevel", 1.5}}},
          {Kind::suppress, "chamfer", "no bevel at the hole", {{"no_rim", 1}}}}},
        {"drilled bracket",
         {{"w", 60}, {"d", 40}, {"t", 6}, {"h", 40}, {"wall", 6}, {"r", 3}, {"redraw", 0}, {"slot", 0}, {"rims_last", 0}},
         &bracket,
         {{Kind::resize, "outline", "width 60 to 90", {{"w", 90}}},
          {Kind::resize, "outline", "height 40 to 70", {{"h", 70}}},
          {Kind::resize, "outline", "depth 40 to 55", {{"d", 55}}},
          {Kind::draw_again, "outline", "the front line drawn again", {{"redraw", 1}}},
          {Kind::divide, "outline", "a slot in the base", {{"slot", 27}}},
          {Kind::reorder, "chamfer", "bevels after the sketch", {{"rims_last", 1}}}}},
        {"Gridfinity bin",
         {{"grid", 42}, {"wall", 1.2}, {"r_cell", 4}, {"units_x", 2}, {"units_y", 1}, {"units_h", 3}, {"lip_first", 0}, {"no_bevel", 0}},
         &bin,
         {{Kind::resize, "outline", "grid 42 to 50", {{"grid", 50}}},
          {Kind::resize, "outline", "wall 1.2 to 2", {{"wall", 2}}},
          {Kind::resize, "pattern", "units_x 2 to 3", {{"units_x", 3}}},
          {Kind::resize, "outline", "units_h 3 to 6", {{"units_h", 6}}},
          {Kind::resize, "outline", "r_cell 4 to 2", {{"r_cell", 2}}},
          {Kind::reorder, "outline", "the lip before the round floor", {{"lip_first", 1}}},
          {Kind::suppress, "chamfer", "no bevel at the lip", {{"no_bevel", 1}}}}},
        {"phone stand",
         {{"w", 80}, {"d", 90}, {"t", 6}, {"h", 90}, {"back", 60}, {"edge", 12}, {"bevel", 1}, {"redraw", 0}, {"cable", 0}, {"front_first", 0}},
         &phone_stand,
         {{Kind::resize, "outline", "width 80 to 60", {{"w", 60}}},
          {Kind::resize, "outline", "back at 60 to 50", {{"back", 50}}},
          {Kind::resize, "outline", "thickness 6 to 10", {{"t", 10}}},
          {Kind::draw_again, "outline", "the left line drawn again", {{"redraw", 1}}},
          {Kind::divide, "outline", "an opening for the cable", {{"cable", 1}}},
          {Kind::resize, "chamfer", "size 1 to 2", {{"bevel", 2}}},
          {Kind::reorder, "fillet", "the front before the back", {{"front_first", 1}}}}},
        {"shelf",
         {{"w", 600}, {"d", 200}, {"t", 18}, {"dado", 18}, {"bevel", 2}, {"third", 0}, {"wider", 0}, {"no_second", 0}, {"second_first", 0}},
         &shelf,
         {{Kind::resize, "extrude", "length 600 to 900", {{"w", 900}}},
          {Kind::resize, "outline", "dadoes 18 to 12", {{"dado", 12}}},
          {Kind::divide, "chamfer", "a third dado through the front edge", {{"third", 1}}},
          {Kind::merge, "chamfer", "a board glued to the end", {{"wider", 100}}},
          {Kind::reorder, "outline", "the second dado first", {{"second_first", 1}}},
          {Kind::suppress, "outline", "no second dado", {{"no_second", 1}}}}},
        {"ESP32 case",
         {{"w", 60}, {"d", 36}, {"h", 25}, {"post", 5}, {"screw", 1.2}, {"second", 0}, {"opening_first", 0}, {"no_hole", 0}},
         &board_case,
         {{Kind::resize, "outline", "width 60 to 80", {{"w", 80}}},
          {Kind::resize, "outline", "posts 5 to 8", {{"post", 8}}},
          {Kind::resize, "hole", "screws 1.2 to 1.5", {{"screw", 1.5}}},
          {Kind::divide, "outline", "a second opening", {{"second", 1}}},
          {Kind::reorder, "outline", "the opening before the posts", {{"opening_first", 1}}},
          {Kind::suppress, "hole", "a post without a hole", {{"no_hole", 1}}}}},
        {"row of blocks",
         {{"n", 3}, {"dx", 25}, {"bore", 4}, {"slot", 0}, {"no_bevel", 0}, {"no_copies", 0}, {"bevel_last", 0}},
         &row_of_blocks,
         {{Kind::resize, "pattern", "3 to 4 blocks", {{"n", 4}}},
          {Kind::resize, "pattern", "25 to 32 apart", {{"dx", 32}}},
          {Kind::merge, "pattern", "side by side", {{"dx", 20}}},
          {Kind::merge, "outline", "side by side, with wider holes", {{"dx", 20}, {"bore", 5}}},
          {Kind::divide, "pattern", "a slot through all tops", {{"slot", 1}}},
          {Kind::divide, "hole", "a slot beside the holes", {{"slot", 1}, {"bore", 5}}},
          {Kind::reorder, "pattern", "the bevel after the copies", {{"bevel_last", 1}}},
          {Kind::suppress, "pattern", "no copies", {{"no_copies", 1}}},
          {Kind::suppress, "chamfer", "no bevels", {{"no_bevel", 1}}}}},
        {"turned knob",
         {{"r", 10}, {"h", 20}, {"redraw", 0}, {"slot", 0}, {"block", 0}, {"groove_last", 0}, {"no_groove", 0}},
         &knob,
         {{Kind::resize, "revolve", "radius 10 to 15", {{"r", 15}}},
          {Kind::resize, "revolve", "height 20 to 30", {{"h", 30}}},
          {Kind::divide, "revolve", "a slot across the top", {{"slot", 1}}},
          {Kind::merge, "revolve", "a block as high as the top", {{"block", 10}}},
          {Kind::draw_again, "revolve", "the bottom line drawn again", {{"redraw", 1}}},
          {Kind::reorder, "revolve", "the groove after the hole", {{"groove_last", 1}}},
          {Kind::suppress, "revolve", "no groove", {{"no_groove", 1}}}}},
        {"rail",
         {{"d", 4}, {"length", 40}, {"redraw", 0}, {"slot", 0}, {"block", 0}, {"hole_first", 0}, {"no_bar", 0}},
         &rail,
         {{Kind::resize, "sweep", "bar 4 to 6", {{"d", 6}}},
          {Kind::resize, "sweep", "straight part 40 to 30", {{"length", 30}}},
          {Kind::divide, "sweep", "a slot through the start of the bar", {{"slot", 1}}},
          {Kind::merge, "sweep", "a block at the end of the bar", {{"block", 1}}},
          {Kind::draw_again, "sweep", "the straight line drawn again", {{"redraw", 1}}},
          {Kind::reorder, "sweep", "the hole before the bar", {{"hole_first", 1}}},
          {Kind::suppress, "sweep", "no bar", {{"no_bar", 1}}}}},
        {"spout",
         {{"a", 20}, {"h", 30}, {"redraw", 0}, {"slot", 0}, {"block", 0}, {"hole_first", 0}, {"no_loft", 0}},
         &spout,
         {{Kind::resize, "loft", "height 30 to 45", {{"h", 45}}},
          {Kind::resize, "loft", "square 20 to 30", {{"a", 30}}},
          {Kind::divide, "loft", "a slot across the top", {{"slot", 1}}},
          {Kind::merge, "loft", "a block as high as the top", {{"block", 10}}},
          {Kind::draw_again, "loft", "a side of the square drawn again", {{"redraw", 1}}},
          {Kind::reorder, "loft", "the hole before the spout", {{"hole_first", 1}}},
          {Kind::suppress, "loft", "no spout", {{"no_loft", 1}}}}},
    };
}

} // namespace corpus
