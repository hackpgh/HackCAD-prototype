#include "core/cam/height_map.h"

#include "core/cam/job.h"
#include "core/cam/machine.h"
#include "core/cam/run_time.h"
#include "core/cam/workpiece.h"
#include "core/eval/key.h"
#include "core/json_fields.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <variant>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;
using json_fields::joined;
using json_fields::others;
using json_fields::text_of;

constexpr double INCH = 25.4;
static_assert(OVER_BLANK > FARTHEST_HEIGHT && CLEARANCE > FARTHEST_HEIGHT); // what moves fast stays over the highest place
/** How far the top of a blank may be from the zero and still be on it, in mm. */
constexpr double ON_ZERO = 0.005;

json::Value text(std::string value) { return {std::move(value)}; }

/** What was changed, by the name of a part of the stamp; the first that differs is told. */
constexpr std::array<std::pair<const char *, const char *>, 7> CHANGES{{{"machine", "The machine was changed"},
                                                                       {"blank", "The blank was changed"},
                                                                       {"zero", "The zero was moved"},
                                                                       {"side", "The side that lies up was changed"},
                                                                       {"holding", "What holds the blank was changed"},
                                                                       {"board", "The board was changed"},
                                                                       {"body", "The part of the job was changed"}}};

std::string point_name(std::size_t point) { return "Point " + std::to_string(point + 1); }

bool is_count(int count) { return count >= FEWEST_POINTS && count <= MOST_POINTS; }

/** The numbers of a line, parted by spaces, commas or semicolons, each with its letter or without; nothing when something else is in it. */
std::optional<std::vector<double>> numbers_in(std::string_view line) {
    constexpr std::string_view BETWEEN = " \t,;", LETTERS = "XYZxyz";
    std::vector<double> result;
    for (std::size_t at = line.find_first_not_of(BETWEEN); at != std::string_view::npos; at = line.find_first_not_of(BETWEEN, at)) {
        const auto end = std::min(line.find_first_of(BETWEEN, at), line.size());
        auto word = line.substr(at, end - at);
        at = end;
        if (const auto letter = LETTERS.find(word.front()); word.size() > 1 && letter != std::string_view::npos) {
            if (letter % 3 != result.size())
                return {};
            word.remove_prefix(1);
        }
        if (word.starts_with('+'))
            word.remove_prefix(1);
        std::string lower(word);
        std::ranges::transform(lower, lower.begin(), [](char one) { return one >= 'A' && one <= 'Z' ? static_cast<char>(one + 32) : one; });
        if (lower == "nan" || lower == "-nan" || lower == "inf" || lower == "-inf" || lower == "infinity" || lower == "-infinity") {
            result.push_back(std::numeric_limits<double>::quiet_NaN());
            continue;
        }
        const auto number = json::parse(lower.starts_with('.') ? "0" + lower : lower.starts_with("-.") ? "-0" + lower.substr(1) : lower);
        const auto *value = number ? number->as<double>() : nullptr;
        if (!value)
            return {};
        result.push_back(*value);
    }
    return result;
}

char upper(char one) { return one >= 'a' && one <= 'z' ? static_cast<char>(one - 32) : one; }
bool is_word(char one) { return (upper(one) >= 'A' && upper(one) <= 'Z') || (one >= '0' && one <= '9'); }

/** The axis that a word names, by itself or as in `Xpos`, `X_mm` and `posX`; a space when it names none. */
char axis_in(std::string_view word) {
    constexpr std::array<std::string_view, 12> BESIDE{"", "POS", "POSITION", "MM", "IN", "INCH", "INCHES", "COORD", "COORDINATE", "AXIS", "VAL", "VALUE"};
    std::string name;
    for (const char one : word)
        name += upper(one);
    const auto is_axis = [](char one) { return one == 'X' || one == 'Y' || one == 'Z'; };
    const auto is_beside = [&](std::string_view rest) { return std::ranges::find(BESIDE, rest) != BESIDE.end(); };
    if (is_axis(name.front()) && is_beside(std::string_view(name).substr(1)))
        return name.front();
    return is_axis(name.back()) && is_beside(std::string_view(name).substr(0, name.size() - 1)) ? name.back() : ' ';
}

/** The names of the columns, such as `XYZ`, when a line has nothing but these letters or names each of them in a word; otherwise empty. */
std::string columns_in(std::string_view line) {
    std::string letters, words;
    bool only = true;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char one = upper(line[i]);
        const bool axis = one == 'X' || one == 'Y' || one == 'Z';
        if (axis)
            letters += one;
        if (is_word(one) && (i == 0 || !is_word(line[i - 1]))) {
            auto end = i;
            while (end < line.size() && is_word(line[end]))
                ++end;
            if (const char named = axis_in(line.substr(i, end - i)); named != ' ')
                words += named;
        }
        only = only && (axis || !is_word(one));
    }
    if (only)
        return letters;
    auto sorted = words;
    std::ranges::sort(sorted);
    return sorted == "XYZ" ? words : "";
}

/** A line that says nothing about a point: empty or a remark. */
bool is_remark(std::string_view line) { return line.empty() || line.front() == '#' || line.front() == ';' || line.front() == '('; }

/** A length that is more than another one, even when both are the same in words. */
std::string more_than(double length, double than, Units units) {
    constexpr double FAR = 1000;
    if (!(length <= FAR))
        return "more than " + stock::length_text(FAR, units);
    const auto shown = stock::length_text(length, units);
    return shown == stock::length_text(than, units) ? "more than " + shown : shown;
}

std::string_view trimmed(std::string_view line) {
    const auto first = line.find_first_not_of(" \t\r");
    return first == std::string_view::npos ? std::string_view() : line.substr(first, line.find_last_not_of(" \t\r") - first + 1);
}

} // namespace

std::size_t HeightMap::count() const {
    return static_cast<std::size_t>(std::ranges::count_if(heights, [](const auto &one) { return one.has_value(); }));
}

bool HeightMap::is_set() const { return on || columns != USUAL_COLUMNS || rows != USUAL_ROWS || !heights.empty() || !dropped.empty() || !unknown.empty(); }

void HeightMap::clear(std::string why) {
    heights.clear();
    area = {};
    measured_for.clear();
    inches.clear();
    forget_confirmed();
    dropped = std::move(why);
}

void HeightMap::forget_confirmed() {
    confirmed.clear();
    unit_confirmed = whole_confirmed = false;
}

namespace {

json::Value numbers_of(const std::vector<std::optional<double>> &all) {
    json::Array result;
    for (const auto &one : all)
        result.push_back(one ? json::Value{*one} : json::Value{});
    return {std::move(result)};
}

} // namespace

json::Value to_json(const HeightMap &map) {
    json::Object object{{"on", json::Value{map.on}}, {"columns", json::Value{static_cast<double>(map.columns)}}, {"rows", json::Value{static_cast<double>(map.rows)}}};
    if (!map.heights.empty()) {
        object.emplace("area", json::Value{json::Array{json::Value{map.area.low.x}, json::Value{map.area.low.y}, json::Value{map.area.high.x}, json::Value{map.area.high.y}}});
        object.emplace("heights", numbers_of(map.heights));
        if (std::ranges::any_of(map.inches, [](const auto &one) { return one.has_value(); }))
            object.emplace("inches", numbers_of(map.inches));
        object.emplace("measuredFor", json::Value{map.measured_for});
    }
    if (!map.confirmed.empty()) {
        json::Array confirmed;
        for (const auto one : map.confirmed)
            confirmed.push_back(json::Value{static_cast<double>(one + 1)});
        object.emplace("confirmed", json::Value{std::move(confirmed)});
    }
    if (map.unit_confirmed)
        object.emplace("unitConfirmed", json::Value{true});
    if (map.whole_confirmed)
        object.emplace("wholeConfirmed", json::Value{true});
    if (!map.dropped.empty())
        object.emplace("dropped", text(map.dropped));
    return joined(map.unknown, std::move(object));
}

HeightMap unreadable_map() {
    HeightMap map{.on = true};
    map.clear("The height map in the file of the project could not be read, so no heights are known. Measure the points again, or turn the height map off.");
    return map;
}

namespace {

/** How the machine that was measured with shows a height. */
struct Reading {
    bool inches = false;
    double z = 1; ///< What its Z shows for 1 mm.
};
std::optional<Reading> reading_in(const json::Object &measured_for) {
    const auto unit = measured_for.find("unit"), z = measured_for.find("z");
    const auto *name = unit == measured_for.end() ? nullptr : unit->second.as<std::string>();
    const auto *shows = z == measured_for.end() ? nullptr : z->second.as<double>();
    if (!name || (*name != "mm" && *name != "in") || !shows || !std::isfinite(*shows) || *shows == 0)
        return {};
    return Reading{.inches = *name == "in", .z = *shows};
}

} // namespace

HeightMap height_map_of(const json::Value &value) {
    HeightMap map{.dropped = text_of(value, "dropped"), .unknown = others(value, {"on", "columns", "rows", "area", "heights", "measuredFor", "inches", "confirmed", "unitConfirmed", "wholeConfirmed", "dropped"})};
    // A file that somebody changed by hand must not become heights that nobody measured, and not a flat cut that nobody asked for.
    const auto *on = value.member("on");
    if (!on || !on->as<bool>())
        return unreadable_map();
    map.on = *on->as<bool>();
    const auto *found = value.member("heights");
    for (const auto &[name, count] : {std::pair{"columns", &map.columns}, {"rows", &map.rows}}) {
        const auto *field = value.member(name);
        if (!field && !found)
            continue;
        const auto *number = field ? field->as<double>() : nullptr;
        if (!number || !(*number >= FEWEST_POINTS && *number <= MOST_POINTS) || *number != std::round(*number))
            return unreadable_map();
        *count = static_cast<int>(*number);
    }
    if (!found)
        return map;
    const auto unreadable = [&] {
        auto none = unreadable_map();
        none.columns = map.columns;
        none.rows = map.rows;
        return none;
    };
    const auto *heights = found->as<json::Array>();
    if (!heights || !map.unknown.empty())
        return unreadable();
    const auto *place = value.member("area");
    const auto *area = place ? place->as<json::Array>() : nullptr;
    const auto *kept = value.member("measuredFor");
    const auto *measured_for = kept ? kept->as<json::Object>() : nullptr;
    if (heights->size() != map.size() || !area || area->size() != 4 || !measured_for || !reading_in(*measured_for))
        return unreadable();
    std::array<double, 4> box{};
    for (std::size_t i = 0; i < box.size(); ++i) {
        const auto *number = (*area)[i].as<double>();
        if (!number || !std::isfinite(*number))
            return unreadable();
        box.at(i) = *number;
    }
    if (box[2] - box[0] < SMALLEST_GRID - 1e-6 || box[3] - box[1] < SMALLEST_GRID - 1e-6)
        return unreadable();
    for (const auto &one : *heights) {
        const auto *number = one.as<double>();
        if (number && !(std::abs(*number) <= FARTHEST_HEIGHT + 1e-9))
            return unreadable();
        map.heights.push_back(number ? std::optional(*number) : std::nullopt);
    }
    map.area = {{box[0], box[1]}, {box[2], box[3]}};
    map.measured_for = *measured_for;
    if (const auto *typed = value.member("inches")) { // without it nobody would be asked about the unit
        const auto *all = typed->as<json::Array>();
        if (!all || all->size() != map.size())
            return unreadable();
        for (const auto &one : *all) {
            if (!one.as<double>() && !std::holds_alternative<std::monostate>(one.content))
                return unreadable();
            map.inches.push_back(one.as<double>() ? std::optional(*one.as<double>()) : std::nullopt);
        }
    }
    for (const auto &[name, answered] : {std::pair{"unitConfirmed", &map.unit_confirmed}, {"wholeConfirmed", &map.whole_confirmed}})
        if (const auto *field = value.member(name); field && field->as<bool>())
            *answered = *field->as<bool>();
    if (const auto *all = value.member("confirmed"); all && all->as<json::Array>())
        for (const auto &one : *all->as<json::Array>())
            for (std::size_t i = 0; i < map.size(); ++i)
                if (const auto *number = one.as<double>(); number && *number == static_cast<double>(i + 1) && !std::ranges::binary_search(map.confirmed, i))
                    map.confirmed.insert(std::ranges::upper_bound(map.confirmed, i), i);
    return map;
}

json::Object stamp_of(const Job &job, const Setup &setup) {
    auto holding = setup.holding;
    holding.confirmed.clear(); // that somebody looked at it changes nothing
    json::Array pins;
    for (const auto &pin : setup.pins)
        pins.push_back(json::Value{json::Array{json::Value{pin.x}, json::Value{pin.y}, json::Value{pin.diameter}}});
    return {{"machine", text(job.machine.id)},
            {"blank", to_json(job.blank)},
            {"zero", to_json(job.zero)},
            {"side", text(setup.flip)},
            {"holding", json::Value{json::Array{to_json(holding), json::Value{std::move(pins)}}}},
            {"board", json::Value{json::Array{text(job.board_revision), json::Value{job.board_thickness}}}},
            {"body", text(job.body)}};
}

void drop_old_heights(Job &job) {
    for (auto &setup : job.setups) {
        if (setup.height_map.heights.empty())
            continue;
        const auto now = stamp_of(job, setup);
        for (const auto &[name, what] : CHANGES) {
            const auto before = setup.height_map.measured_for.find(name);
            if (before != setup.height_map.measured_for.end() && json::write(before->second) == json::write(now.at(name)))
                continue;
            setup.height_map.clear(std::string(what) + " after the heights were measured, so they do not count any more. Measure the points again.");
            break;
        }
    }
}

std::string place_key(const Workpiece &piece) {
    eval::Hasher hash;
    for (const double one : {piece.block.low.x, piece.block.low.y, piece.block.high.x, piece.block.high.y, piece.blank_top, piece.blank_bottom})
        hash.add(std::round(one * 1000));
    return eval::text_of(hash.key());
}

std::string reading_key(const Machine &machine) {
    eval::Hasher hash;
    hash.add(std::string_view(machine.id)).add(std::string_view(machine.units));
    for (const auto &axis : machine.axes)
        hash.add(axis.direction).add(axis.scale);
    return eval::text_of(hash.key());
}

json::Object reading_stamp(const Machine &machine) { return {{"unit", text(machine.units)}, {"z", json::Value{reading_of(1, machine)}}}; }

std::string zero_fault(const Workpiece &piece, Units units) {
    if (std::abs(piece.blank_top) <= ON_ZERO)
        return {};
    return "Heights are measured from the copper, and the Z zero of this job is " + stock::length_text(std::abs(piece.blank_top), units) + (piece.blank_top > 0 ? " below it" : " above it") + ". Set the Z zero of the job to the top of the blank.";
}

cutting::Box grid_area(const cutting::Box &cut) {
    if (cut.empty())
        return cut;
    const auto wide = [](double &low, double &high) {
        constexpr double STEP = 100;
        low = std::floor(low * STEP + 1e-6) / STEP;
        high = std::ceil(high * STEP - 1e-6) / STEP;
        if (const double lacks = SMALLEST_GRID - (high - low); lacks > 0) {
            low -= lacks / 2;
            high += lacks / 2;
        }
    };
    auto result = cut;
    wide(result.low.x, result.high.x);
    wide(result.low.y, result.high.y);
    return result;
}

double reading_of(double height, const Machine &machine) { return height * machine.axes[2].direction * machine.axes[2].scale; }
double height_of(double reading, const Machine &machine) { return reading / (machine.axes[2].direction * machine.axes[2].scale); }

// trace: R-CAM-037.C7
std::string height_fault(std::size_t point, double height, Units units) {
    if (std::isnan(height))
        return point_name(point) + " has no number for its height. Measure it again.";
    if (std::abs(height) > FARTHEST_HEIGHT + 1e-9)
        return point_name(point) + " is " + more_than(std::abs(height), FARTHEST_HEIGHT, units) + (height < 0 ? " low" : " high") + ". Measure it again.";
    return {};
}

std::vector<Question> questions_of(const HeightMap &map) {
    auto result = questions_in(map.heights, map.columns, map.rows, map.area);
    if (const auto reading = reading_in(map.measured_for))
        if (const auto unit = unit_in(map.heights, map.inches, reading->inches))
            result.insert(result.begin(), *unit);
    return result;
}

std::vector<Question> open_questions(const HeightMap &map) {
    auto result = questions_of(map);
    std::erase_if(result, [&](const Question &one) {
        return one.about == Question::About::unit ? map.unit_confirmed : one.about == Question::About::whole ? map.whole_confirmed : std::ranges::binary_search(map.confirmed, one.point);
    });
    return result;
}

namespace {

/** The height of a point and what was entered for it: who chose the wrong unit finds it here. */
std::string entered(const HeightMap &map, std::size_t point) {
    const auto inches = point < map.inches.size() ? map.inches[point] : std::nullopt;
    return stock::decimals(map.heights[point].value_or(0)) + " mm, entered " + (inches ? "as " + stock::decimals(*inches) + " in" : "in mm");
}

/** A number that may be very small, because it was meant in the other unit. */
std::string fine(double value) {
    constexpr double STEP = 1e5;
    const double even = std::round(value * STEP) / STEP;
    std::array<char, 340> digits{};
    return {digits.data(), std::to_chars(digits.data(), digits.data() + digits.size(), even == 0 ? 0 : even, std::chars_format::fixed).ptr};
}

std::string unit_text(const HeightMap &map, const Question &question) {
    const auto reading = reading_in(map.measured_for).value_or(Reading{});
    const std::string was = reading.inches ? "mm" : "inches", works = reading.inches ? "inches" : "mm";
    const double shown = question.by * reading.z;
    const auto in_mm = fine(shown) + " mm", in_inches = fine(shown / INCH) + " in";
    const auto all = std::to_string(map.size());
    return (question.count == map.size() ? "All " + all + " heights were" : std::to_string(question.count) + " of " + all + (question.count == 1 ? " heights was" : " heights were")) + " entered in " + was + ", but the machine works in " + works + ". " +
           point_name(question.point) + ", for example: " + (reading.inches ? in_mm + " is " + in_inches : in_inches + " is " + in_mm) + ". Were they really read in " + was + "? If not, enter them again in " + works + ". If they were, confirm it.";
}

/** About the surface at the zero, the height that is farthest from it, or both at once. */
std::string whole_text(const HeightMap &map, const Question &question, Units units) {
    std::string result;
    if (question.off_zero) {
        const bool is_near = OFF_ZERO + SLOPES * question.away < MOST_OFF_ZERO;
        const auto height = more_than(std::abs(question.by), OFF_ZERO, units) + (question.by < 0 ? " lower" : " higher");
        result = (question.away > 0 ? "The heights begin " + height + " than the zero of the job, " + (is_near ? "only " : "") + stock::length_text(question.away, units) + " away from it. " + (is_near ? "The copper is at 0 there, and a board seldom slopes so much on so short a way. " : "A long board may slope so much, but a wrong unit or sign is more likely. ")
                                    : "By the heights the copper at the zero of the job is " + height + " than 0, but Z is set to 0 on it there. ") +
                 point_name(question.point) + ", the nearest one, is " + entered(map, question.point) + ". ";
    }
    if (question.farthest && (!question.off_zero || *question.farthest != question.point)) {
        const double height = map.heights[*question.farthest].value_or(0);
        // One that is farther has a question of its own.
        const bool most = std::ranges::none_of(map.heights, [&](const auto &one) { return std::abs(one.value_or(0)) > std::abs(height) + 1e-9; });
        result += point_name(*question.farthest) + (most ? " is the farthest from 0, " : " is far from 0 too, ") + more_than(std::abs(height), FAR_OFF, units) + (height < 0 ? " lower" : " higher") + " than the zero. It is " + entered(map, *question.farthest) + ". " + (question.off_zero ? "" : "Few boards are so uneven. ");
    }
    return result + "Check the unit and the sign, and whether Z was 0 at the zero. Measure again, or confirm the heights if they are right.";
}

} // namespace

std::string question_text(const HeightMap &map, const Question &question, Units units) {
    const auto name = point_name(question.point);
    const auto lower_name = "point " + std::to_string(question.point + 1), other = "point " + std::to_string(question.other + 1);
    switch (question.about) {
    case Question::About::around:
        return name + " is " + more_than(std::abs(question.by), STANDS_OUT, units) + (question.by < 0 ? " lower" : " higher") + " than the points around it suggest. It is " + entered(map, question.point) + ". Measure it again, or confirm it if it is right.";
    case Question::About::neighbour:
        return name + " and " + other + " are neighbours, and their heights differ by " + more_than(std::abs(question.by), LARGE_STEP, units) + ". " + name + " is " + entered(map, question.point) + ", and " + other + " is " + entered(map, question.other) + ". Check the unit and the sign of both. Measure them again, or confirm " + lower_name + " if it is right.";
    case Question::About::unit:
        return unit_text(map, question);
    case Question::About::whole:
        break;
    }
    return whole_text(map, question, units);
}

std::string questions_text(const HeightMap &map, const std::vector<Question> &questions, Units units) {
    const auto more = questions.size() - 1;
    return question_text(map, questions.front(), units) + (more > 1 ? " " + std::to_string(more) + " more questions are open." : more == 1 ? " 1 more question is open." : "");
}

void confirm(HeightMap &map, const Question &question) {
    if (question.about == Question::About::unit)
        map.unit_confirmed = true;
    else if (question.about == Question::About::whole)
        map.whole_confirmed = true;
    else
        map.confirmed.insert(std::ranges::upper_bound(map.confirmed, question.point), question.point);
}

std::variant<std::vector<double>, std::string> heights_in(std::string_view text, const cutting::Box &area, int columns, int rows, const Machine &machine, bool inches, Units units) {
    constexpr std::size_t LONGEST = 1'000'000;
    if (text.size() > LONGEST)
        return "This file is too large for the heights of a board.";
    const auto wanted = grid_points(area, columns, rows);
    std::vector<std::optional<double>> found(wanted.size());
    std::size_t number = 0;
    for (std::size_t at = 0; at < text.size();) {
        const auto end = std::min(text.find('\n', at), text.size());
        const auto line = trimmed(text.substr(at, end - at));
        at = end + 1;
        ++number;
        const auto where = "Line " + std::to_string(number);
        if (const auto columns = columns_in(line); !columns.empty() && columns != "XYZ") {
            std::string named;
            for (const char one : columns)
                named += (named.empty() ? "" : " ") + std::string(1, one);
            return where + " names the columns " + named + ". Only X Y Z can be read, in this order. Save the results again with the columns in this order.";
        }
        if (is_remark(line) || !columns_in(line).empty())
            continue;
        if (line.starts_with("[PRB:"))
            return where + " holds a position of the machine and not one from the zero of the job, so it cannot be used. Type the heights by hand.";
        const auto values = numbers_in(line);
        if (!values || values->size() != 3)
            return where + " is not X, Y and Z. Each line needs these three numbers, with a point for the decimals.";
        const double factor = inches ? INCH : 1;
        const auto place = [&](std::size_t axis) { return (*values)[axis] * factor / (machine.axes.at(axis).direction * machine.axes.at(axis).scale); };
        const Point here{place(0), place(1)};
        if (!std::isfinite(here.x) || !std::isfinite(here.y))
            return where + " has no place for its point.";
        const auto nearest = static_cast<std::size_t>(std::ranges::min_element(wanted, {}, [&](const Point &one) { return cutting::apart(one, here); }) - wanted.begin());
        if (const double off = cutting::apart(wanted[nearest], here); off > GRID_GIVES + 1e-9)
            return point_name(nearest) + " is the nearest one to line " + std::to_string(number) + ", and that is " + more_than(off, GRID_GIVES, units) + " beside it. The file is for another grid, zero, side or unit.";
        if (found[nearest])
            return point_name(nearest) + " is in the file twice. Load a file with one run of the probe.";
        const double height = place(2);
        if (auto fault = height_fault(nearest, height, units); !fault.empty())
            return fault;
        found[nearest] = height;
    }
    std::vector<double> result;
    for (std::size_t i = 0; i < found.size(); ++i) {
        if (!found[i])
            return point_name(i) + " is missing: the file has " + std::to_string(std::ranges::count_if(found, [](const auto &one) { return one.has_value(); })) + " of " + std::to_string(found.size()) + " points. Measure all of them.";
        result.push_back(*found[i]);
    }
    return result;
}

Levelling levelling_of(const Job &job, const Setup &setup, const Workpiece &piece, Units units) {
    const auto &map = setup.height_map;
    if (!map.on)
        return {};
    if (auto fault = zero_fault(piece, units); !fault.empty())
        return {.problem = std::move(fault)};
    if (!map.complete()) {
        if (!map.dropped.empty())
            return {.problem = map.dropped};
        return {.problem = "The height map has " + std::to_string(map.count()) + " of " + std::to_string(map.size()) + " points. Measure the others, or turn the height map off."};
    }
    // The commands drop heights that are out of date; a file that was changed elsewhere is found here.
    Job same = job;
    same.setups = {setup};
    drop_old_heights(same);
    if (const auto &left = same.setups.front().height_map; !left.complete())
        return {.problem = left.dropped};
    const auto kept = map.measured_for.find("place");
    const auto *place = kept == map.measured_for.end() ? nullptr : kept->second.as<std::string>();
    if (!place || *place != place_key(piece))
        return {.problem = "The blank lies or measures differently than when the heights were measured. Measure all points again."};
    if (!is_count(map.columns) || !is_count(map.rows))
        return {.problem = "The grid of the height map cannot be used. Choose its columns and rows again."};
    std::vector<double> heights;
    for (std::size_t i = 0; i < map.heights.size(); ++i) {
        if (auto fault = height_fault(i, *map.heights[i], units); !fault.empty())
            return {.problem = std::move(fault)};
        heights.push_back(*map.heights[i]);
    }
    if (const auto questions = open_questions(map); !questions.empty())
        return {.problem = questions_text(map, questions, units)};
    return {.surface = Surface(map.area, map.columns, map.rows, std::move(heights))};
}

} // namespace core::cam
