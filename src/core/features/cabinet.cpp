#include "core/features/cabinet.h"

#include "core/stock/library.h"

#include <algorithm>
#include <charconv>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace features::cabinet {
namespace {

double by_role(const std::map<std::string, double, std::less<>> &all, std::string_view role) {
    const auto found = all.find(role);
    return found == all.end() ? 0 : found->second;
}

/** A drawer and its part from a role such as `2.front`. */
std::pair<int, std::string_view> parts_of(std::string_view role) {
    const auto point = role.find('.');
    int number = 0;
    if (point != std::string_view::npos)
        std::from_chars(role.data(), role.data() + point, number);
    return {number, point == std::string_view::npos ? role : role.substr(point + 1)};
}

/** Where the front of a drawer lies: its lower edge and its height. */
std::pair<double, double> front_of(const Drawers &drawers, int drawer) {
    const auto heights = front_heights(drawers);
    double top = drawers.in.top + (drawers.inset ? -INSET : OVERLAY);
    for (int i = 0; i + 1 < drawer; ++i)
        top -= heights[static_cast<std::size_t>(i)] + BETWEEN;
    const double height = heights[static_cast<std::size_t>(std::clamp(drawer, 1, static_cast<int>(heights.size())) - 1)];
    return {top - height, height};
}

/** The outside of the box behind a front, its low corner and its size. */
std::pair<kernel::Vec3, kernel::Vec3> box_of(const Drawers &drawers, int drawer) {
    const auto [low, height] = front_of(drawers, drawer);
    const double behind = drawers.inset ? by_role(drawers.thickness, drawer_role(drawer, "front")) : 0;
    return {{drawers.in.left + drawers.slide.gap, drawers.in.front + behind, low + LOWER / 2},
            {drawers.in.right - drawers.in.left - 2 * drawers.slide.gap, drawers.slide.length, height - LOWER}};
}

} // namespace

char across(const Board &board) { return static_cast<char>('x' + 'y' + 'z' - board.along - board.up); }

kernel::Vec3 size(const Board &board) {
    const auto along = [&](char axis) { return axis == board.along ? board.length : axis == board.up ? board.thickness : board.width; };
    return {along('x'), along('y'), along('z')};
}

kernel::Vec3 high(const Board &board) {
    const auto all = size(board);
    return {board.low.x + all.x, board.low.y + all.y, board.low.z + all.z};
}

const std::vector<std::string> &roles() {
    static const std::vector<std::string> all{"left", "right", "bottom", "top", "back"};
    return all;
}

const std::vector<std::string> &drawer_roles() {
    static const std::vector<std::string> all{"front", "left", "right", "boxfront", "boxback", "bottom"};
    return all;
}

std::string drawer_role(int drawer, std::string_view part) { return std::to_string(drawer) + "." + std::string(part); }

std::string called(std::string_view role) {
    static const std::map<std::string, std::string, std::less<>> cabinet{
        {"left", "Left side"}, {"right", "Right side"}, {"bottom", "Bottom"}, {"top", "Top"}, {"back", "Back"}};
    static const std::map<std::string, std::string, std::less<>> drawer{{"front", "front"},        {"left", "left side"},   {"right", "right side"},
                                                                        {"boxfront", "box front"}, {"boxback", "box back"}, {"bottom", "bottom"},
                                                                        {"slides", "slides"}};
    const auto [number, part] = parts_of(role);
    const auto &names = number > 0 ? drawer : cabinet;
    const auto found = names.find(part);
    const auto word = found == names.end() ? std::string(part) : found->second;
    return number > 0 ? "Drawer " + std::to_string(number) + " " + word : word;
}

std::optional<Problem> problem(const Cabinet &cabinet, core::Units units) {
    const auto thick = [&](const char *role) { return by_role(cabinet.thickness, role); };
    const double back = thick("back") > 0 ? thick("back") + BACK_IN + std::max(0.0, by_role(cabinet.offset, "back")) : 0;
    for (const auto &[field, given, needed] : {std::tuple{"width", cabinet.width, thick("left") + thick("right")},
                                               std::tuple{"depth", cabinet.depth, back}, std::tuple{"height", cabinet.height, thick("bottom") + thick("top")}})
        if (!(given > needed + 0.001))
            return Problem{field, "No room inside: the " + std::string(field) + " must be more than " + stock::length_text(needed, units), needed};
    for (const char *role : {"left", "right", "bottom", "top"})
        if (const double offset = by_role(cabinet.offset, role); !(cabinet.depth + offset > back + 0.001))
            return Problem{"offset", called(role) + ": nothing of it is left in front of the back"};
    if (by_role(cabinet.offset, "back") + BACK_IN < -0.001)
        return Problem{"offset", "Back: it would stand out behind the sides"};
    return std::nullopt;
}

Board board(const Cabinet &cabinet, std::string_view role) {
    const auto thick = [&](const char *of) { return by_role(cabinet.thickness, of); };
    const double own = by_role(cabinet.thickness, role), offset = by_role(cabinet.offset, role);
    const double inside = cabinet.width - thick("left") - thick("right");
    if (role == "left" || role == "right")
        return {.low = {role == "left" ? 0 : cabinet.width - own, -offset, 0}, .length = cabinet.height, .width = cabinet.depth + offset,
                .thickness = own, .along = 'z', .up = 'x'};
    if (role == "back")
        return {.low = {thick("left"), cabinet.depth - BACK_IN - offset - own, thick("bottom")},
                .length = cabinet.height - thick("bottom") - thick("top"), .width = inside, .thickness = own, .along = 'z', .up = 'y',
                .longer = 2 * GROOVE, .wider = 2 * GROOVE};
    return {.low = {thick("left"), -offset, role == "top" ? cabinet.height - own : 0}, .length = inside, .width = cabinet.depth + offset,
            .thickness = own, .along = 'x', .up = 'z', .longer = 2 * GROOVE};
}

Opening opening(const Cabinet &cabinet) {
    const auto left = board(cabinet, "left"), right = board(cabinet, "right"), bottom = board(cabinet, "bottom"), top = board(cabinet, "top");
    // Fronts lie on the edge that stands out most.
    const double front = std::min({left.low.y, right.low.y, bottom.low.y, top.low.y});
    const double back = by_role(cabinet.thickness, "back") > 0 ? board(cabinet, "back").low.y : cabinet.depth;
    return {.left = high(left).x, .right = right.low.x, .bottom = high(bottom).z, .top = top.low.z, .front = front, .depth = back - front};
}

std::vector<double> front_heights(const Drawers &drawers) {
    const int count = std::clamp(drawers.count, 1, MOST_DRAWERS);
    const double all = drawers.in.top - drawers.in.bottom + (drawers.inset ? -2 * INSET : 2 * OVERLAY) - (count - 1) * BETWEEN;
    double shares = 0;
    for (int i = 0; i < count; ++i)
        shares += drawers.graduated ? count + i : 1;
    std::vector<double> heights;
    for (int i = 0; i < count; ++i)
        heights.push_back(all * (drawers.graduated ? count + i : 1) / shares);
    return heights;
}

double needed_depth(const Drawers &drawers) {
    return drawers.slide.length + BEHIND + (drawers.inset ? by_role(drawers.thickness, drawer_role(1, "front")) : 0);
}

std::optional<Problem> problem(const Drawers &drawers, core::Units units) {
    const auto text = [&](double length) { return stock::length_text(length, units); };
    const auto &slide = drawers.slide;
    if (drawers.count < 1 || drawers.count > MOST_DRAWERS)
        return Problem{"count", "A cabinet takes 1 to " + std::to_string(MOST_DRAWERS) + " drawers"};
    if (const double needed = needed_depth(drawers); needed > drawers.in.depth + 0.001)
        return Problem{"slides", slide.name + " slides need " + text(needed) + " inside; this cabinet has " + text(drawers.in.depth)};
    double thickest = 0;
    for (int i = 1; i <= drawers.count; ++i)
        thickest = std::max(thickest, by_role(drawers.thickness, drawer_role(i, "left")) + by_role(drawers.thickness, drawer_role(i, "right")));
    if (const double wide = drawers.in.right - drawers.in.left - 2 * slide.gap; !(wide > thickest + INCH))
        return Problem{"slides", "The opening is too narrow for drawers with these slides: " + text(drawers.in.right - drawers.in.left)};
    const auto heights = front_heights(drawers);
    const double least = std::max(slide.height, BOTTOM_UP + INCH / 2) + LOWER;
    if (const double lowest = *std::ranges::min_element(heights); lowest < least - 0.001)
        return Problem{"count", "Too many drawers for this height: the lowest front would be " + text(std::max(lowest, 0.0)) +
                                    ", and with these slides it needs " + text(least)};
    return std::nullopt;
}

Board board(const Drawers &drawers, std::string_view role) {
    const auto [drawer, part] = parts_of(role);
    const auto thick = [&](const char *of) { return by_role(drawers.thickness, drawer_role(drawer, of)); };
    const double own = by_role(drawers.thickness, role);
    if (part == "front") {
        const auto [low, height] = front_of(drawers, drawer);
        const double over = drawers.inset ? -INSET : OVERLAY;
        return {.low = {drawers.in.left - over, drawers.in.front - (drawers.inset ? 0 : own), low},
                .length = drawers.in.right - drawers.in.left + 2 * over, .width = height, .thickness = own, .along = 'x', .up = 'y'};
    }
    const auto [low, all] = box_of(drawers, drawer);
    const double inside = all.x - thick("left") - thick("right");
    if (part == "left" || part == "right")
        return {.low = {part == "left" ? low.x : low.x + all.x - own, low.y, low.z}, .length = all.y, .width = all.z, .thickness = own,
                .along = 'y', .up = 'x'};
    if (part == "bottom")
        return {.low = {low.x + thick("left"), low.y + thick("boxfront"), low.z + BOTTOM_UP},
                .length = all.y - thick("boxfront") - thick("boxback"), .width = inside, .thickness = own, .along = 'y', .up = 'z',
                .longer = 2 * GROOVE, .wider = 2 * GROOVE};
    return {.low = {low.x + thick("left"), part == "boxfront" ? low.y : low.y + all.y - own, low.z}, .length = inside, .width = all.z,
            .thickness = own, .along = 'x', .up = 'y', .longer = 2 * GROOVE};
}

std::vector<Board> slides(const Drawers &drawers, int drawer) {
    const auto [low, all] = box_of(drawers, drawer);
    const auto &slide = drawers.slide;
    std::vector<Board> both;
    for (const double x : {low.x - slide.gap, low.x + all.x})
        both.push_back({.low = {x, low.y, low.z + (all.z - slide.height) / 2}, .length = slide.length, .width = slide.height, .thickness = slide.gap,
                        .along = 'y', .up = 'x'});
    return both;
}

} // namespace features::cabinet
