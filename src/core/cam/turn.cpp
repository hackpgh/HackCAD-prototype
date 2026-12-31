#include "core/cam/turn.h"

#include "core/cam/order.h"
#include "core/cam/remaining.h"
#include "core/cam/toolpath.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::cam {

namespace {

using cutting::Point;

/** Lengths this close are the same. */
constexpr double SAME = 1e-6;

Point on_blank(const Pin &pin, const Footprint &blank) { return {pin.x - blank.low.x, pin.y - blank.low.y}; }

/** A length up to the next step that is shown: 0.01 mm or 0.001 in. */
double rounded_up(double mm, Units units) {
    const double step = units == Units::mm ? 0.01 : 0.0254;
    return std::ceil(mm / step - SAME) * step;
}

/** A length that was rounded up; a fraction could be less than it. */
std::string at_least_text(double mm, Units units) { return stock::length_text(mm, units == Units::mm ? units : Units::inch_decimals); }

/** How far something is off, always with a decimal: `1.0 in`. */
std::string distance_text(double mm, Units units) {
    const bool metric = units == Units::mm;
    auto text = stock::decimals(std::round(mm / (metric ? 0.01 : 0.0254)) * (metric ? 0.01 : 0.001));
    if (text.find('.') == std::string::npos)
        text += ".0";
    return text + (metric ? " mm" : " in");
}

/** The turn of a setup from how the first one has the blank, in which the pin holes are drilled. */
Turn from_first(const Job &job, std::size_t setup) { return turn_between(job.setups.front().flip, job.setups[setup].flip); }

/** Whether the blank has to come back to its place before a setup. */
bool needs_pins(const Job &job, std::size_t setup) { return setup > 0 && turn_before(job, setup) != Turn::stays; }

struct Names {
    const char *front, *back;
};
Names moved_edges(Turn turn) { return turn == Turn::over_y ? Names{"left", "right"} : Names{"front", "back"}; }

std::string pin_name(std::size_t place) { return "pin " + std::to_string(place + 1); }
/** With its setup when more than one has pins. */
std::string pin_name_in(const Job &job, const Setup &setup, std::size_t place) {
    const auto with_pins = std::ranges::count_if(job.setups, [](const Setup &one) { return !one.pins.empty(); });
    return pin_name(place) + (with_pins > 1 ? " of setup " + setup.name : std::string());
}

/** The widest bit that cuts the outline; nothing while it has none. */
const Bit *outline_bit(const Job &job) {
    const Bit *widest = nullptr;
    for (const auto &setup : job.setups)
        for (const auto &operation : setup.operations)
            if (const auto *tool = operation.on && is_outline(operation) ? tool_in(job, operation.tool) : nullptr; tool && tool->bit)
                if (!widest || tool->bit->width() > widest->width())
                    widest = &*tool->bit;
    return widest;
}

/** The part in a setup, from the corner of the blank. */
cutting::Box part_on_blank(const Box &part, const Frame &frame, const Footprint &blank) {
    cutting::Box result;
    for (const auto &corner : {part.low, part.high}) {
        const auto at = frame.in_machine(corner);
        result.add(Point{at.x - blank.low.x, at.y - blank.low.y});
    }
    return result;
}

/** How far a point is from a box; 0 in it. */
double away(const cutting::Box &box, Point p) { return std::hypot(std::max({box.low.x - p.x, 0.0, p.x - box.high.x}), std::max({box.low.y - p.y, 0.0, p.y - box.high.y})); }

/** Whether the part is somewhere over or under a disc; a part that the kernel cannot tell counts as there. */
bool in_part(const Workpiece &piece, Point at, double radius) {
    return blocked(piece, Space({{cutting::arc(at, radius, 0, 2 * std::numbers::pi)}}), piece.bottom - 1, piece.top + 1).value_or(true);
}

/** Two pins that are far enough apart to hold a blank. */
bool are_two(const std::vector<Pin> &pins) {
    for (std::size_t i = 0; i < pins.size(); ++i)
        for (std::size_t j = 0; j < i; ++j)
            if (apart(Point{pins[i].x, pins[i].y}, Point{pins[j].x, pins[j].y}) > (pins[i].diameter + pins[j].diameter) / 2)
                return true;
    return false;
}

/** How far each hole ends up from the nearest pin of its size. */
std::vector<double> how_far_off(const std::vector<Pin> &pins, const Footprint &blank, Turn turn) {
    std::vector<double> result;
    for (const auto &hole : pins) {
        const auto lands = turned(on_blank(hole, blank), turn, blank);
        double least = 1e300;
        for (const auto &pin : pins)
            if (std::abs(pin.diameter - hole.diameter) < SAME)
                least = std::min(least, apart(lands, on_blank(pin, blank)));
        result.push_back(least);
    }
    return result;
}

/** Whether a cut around the part goes through the blank; a step around a part of it does not. One that is not known counts as the outline. */
bool frees_the_part(const Operation &operation, const std::optional<Workpiece> &piece) {
    if (!piece || operation.geometry.empty())
        return true;
    const auto target = target_of(*piece->body, operation.geometry);
    if (!target.problem.empty())
        return true;
    const auto room = room_of(operation, *piece, target.chosen, 0);
    return !room.problem.empty() || std::ranges::any_of(room.floors, &Floor::through);
}

} // namespace

Turn turn_between(std::string_view from, std::string_view to) {
    if (from == to)
        return Turn::stays;
    if (from != "none" && to != "none")
        return Turn::half;
    return (from == "none" ? to : from) == "x" ? Turn::over_x : Turn::over_y;
}

const char *name_of(Turn turn) {
    switch (turn) {
    case Turn::over_x: return "over_x";
    case Turn::over_y: return "over_y";
    case Turn::half: return "half";
    case Turn::stays: break;
    }
    return "stays";
}

Turn turn_before(const Job &job, std::size_t setup) { return turn_between(setup == 0 ? std::string_view("none") : std::string_view(job.setups[setup - 1].flip), job.setups[setup].flip); }

// trace: R-CAM-018.C4
std::string turn_sentence(const Job &job, std::size_t setup) {
    const auto turn = turn_before(job, setup);
    if (turn == Turn::stays)
        return setup == 0 ? std::string() : "Leave the blank as it lies.";
    const auto [from, to] = moved_edges(turn);
    const auto moves = std::string("so that the ") + from + " edge goes to the " + to + ".";
    if (turn == Turn::half)
        return "Turn the blank half round on the table " + moves + " The same side stays up.";
    if (setup == 0)
        return "The first setup cuts the underside. Lay the blank as the drawing shows it, then turn it over " + moves;
    return "Turn the blank over " + moves;
}

Footprint footprint_of(const Box &blank, const Zero &zero, std::string_view flip) {
    const auto frame = frame_of(blank, zero, flip);
    const auto a = frame.in_machine(blank.low), b = frame.in_machine(blank.high);
    return {.low = {std::min(a.x, b.x), std::min(a.y, b.y)}, .width = std::abs(a.x - b.x), .height = std::abs(a.y - b.y)};
}

Point turned(Point place, Turn turn, const Footprint &blank) {
    if (turn == Turn::over_y || turn == Turn::half)
        place.x = blank.width - place.x;
    if (turn == Turn::over_x || turn == Turn::half)
        place.y = blank.height - place.y;
    return place;
}

std::vector<PinHole> holes_in(const Job &job, std::size_t setup, const Box &blank) {
    const auto here = footprint_of(blank, job.zero, job.setups[setup].flip);
    // Where a pin stands it has its own name; after a half turn the hole of another one is there.
    auto result = standing_pins(job, setup);
    for (const auto &each : job.setups) {
        const auto own = footprint_of(blank, job.zero, each.flip);
        for (std::size_t i = 0; i < each.pins.size(); ++i) {
            const auto at = turned(on_blank(each.pins[i], own), from_first(job, setup), here) + here.low;
            const auto same = [&](const PinHole &one) { return apart(one.at, at) <= PIN_OFF && std::abs(one.diameter - each.pins[i].diameter) < SAME; };
            if (std::ranges::none_of(result, same))
                result.push_back({.at = at, .diameter = each.pins[i].diameter, .name = pin_name_in(job, each, i)});
        }
    }
    return result;
}

std::vector<PinHole> standing_pins(const Job &job, std::size_t setup) {
    while (setup > 0 && job.setups[setup].pins.empty() && turn_before(job, setup) == Turn::stays)
        --setup;
    std::vector<PinHole> result;
    if (setup > 0)
        for (std::size_t i = 0; i < job.setups[setup].pins.size(); ++i) {
            const auto &pin = job.setups[setup].pins[i];
            result.push_back({.at = {pin.x, pin.y}, .diameter = pin.diameter, .name = pin_name_in(job, job.setups[setup], i)});
        }
    return result;
}

std::string first_upper(std::string name) {
    name.front() = static_cast<char>(name.front() - 'a' + 'A');
    return name;
}

double pin_height(double thickness) { return thickness / 2; }

std::size_t place_of(const Job &job, std::string_view setup) { return static_cast<std::size_t>(std::ranges::find(job.setups, setup, &Setup::id) - job.setups.begin()); }

NewPins new_pins(const Model &model, const Job &job, std::size_t setup, double diameter, const std::vector<double> &edges) {
    const auto placed = place(model, job.body, job.blank);
    if (!placed.problem.empty())
        return {.problem = placed.problem};
    const auto &flip = job.setups[setup].flip;
    const auto blank = footprint_of(*placed.blank, job.zero, flip);
    auto turn = from_first(job, setup);
    if (turn == Turn::stays)
        turn = turn_before(job, setup);
    if (edges.empty())
        for (std::size_t i = 0; i < job.setups.size(); ++i) {
            if (i == setup || !are_two(job.setups[i].pins))
                continue;
            auto pins = job.setups[i].pins;
            const auto there = footprint_of(*placed.blank, job.zero, job.setups[i].flip);
            for (auto &pin : pins)
                pin = {.x = pin.x - there.low.x + blank.low.x, .y = pin.y - there.low.y + blank.low.y, .diameter = pin.diameter};
            const auto off = how_far_off(pins, blank, from_first(job, setup));
            if (std::ranges::all_of(pins, [&](const Pin &pin) { return std::abs(pin.diameter - diameter) < SAME; }) && std::ranges::all_of(off, [](double one) { return one <= PIN_OFF; }))
                return {.pins = std::move(pins)};
        }
    // Along the line that the blank is turned around: from left to right, or from front to back.
    const bool upright = turn == Turn::over_y;
    const auto part = part_on_blank(*placed.part, frame_of(*placed.blank, job.zero, flip), blank);
    const double whole = upright ? blank.height : blank.width;
    std::array<double, 2> gaps = upright ? std::array{part.low.y, whole - part.high.y} : std::array{part.low.x, whole - part.high.x};
    if (turn == Turn::half) // each pin comes to the place of the other
        gaps.fill(std::min(gaps[0], gaps[1]));
    const double needed = diameter + 2 * PIN_WALL;
    std::array<double, 2> from_edge{};
    for (std::size_t i = 0; i < 2; ++i) {
        if (edges.size() == 2) {
            from_edge[i] = edges[i];
            continue;
        }
        if (gaps[i] < needed - SAME) {
            const double margin = rounded_up(needed, model.units);
            const auto text = at_least_text(margin, model.units);
            if (job.blank.kind == "margin")
                return {.problem = "The margin must be at least " + text + " for these pins.", .margin = margin};
            return {.problem = "Between the part and the edge of the blank there must be at least " + text + " for these pins. Take a larger blank."};
        }
        // In the middle of a narrow margin, near to the edge of a wide one: a bit has to get past later.
        from_edge[i] = std::min(gaps[i] / 2, std::max(diameter, PIN_WALL + diameter / 2));
        const auto *bit = outline_bit(job);
        if (const double most = bit ? gaps[i] - bit->width() - PIN_CLEAR - diameter / 2 : from_edge[i]; most >= PIN_WALL + diameter / 2 - SAME)
            from_edge[i] = std::min(from_edge[i], most);
    }
    const double middle = (upright ? blank.width : blank.height) / 2;
    NewPins result;
    for (const double along : {from_edge[0], whole - from_edge[1]}) {
        const auto at = (upright ? Point{middle, along} : Point{along, middle}) + blank.low;
        result.pins.push_back({.x = at.x, .y = at.y, .diameter = diameter});
    }
    return result;
}

PinCheck check_pins(const Model &model, const Job &job, std::size_t setup, const Placed &placed, const Workpiece *piece) {
    PinCheck result;
    const auto &pins = job.setups[setup].pins;
    if ((pins.empty() && !needs_pins(job, setup)) || !placed.blank)
        return result;
    const auto wrong = [&](std::string text) { result.text = result.problem = std::move(text); };
    if (pins.empty()) {
        wrong("No pins hold the blank in its place after the turn. Add two.");
        return result;
    }
    const auto blank = footprint_of(*placed.blank, job.zero, job.setups[setup].flip);
    result.off = how_far_off(pins, blank, from_first(job, setup));
    result.text = "Pin holes line up";
    if (!are_two(pins))
        wrong("One pin does not keep the blank from turning. Add a second one.");
    for (std::size_t i = pins.size(); i-- > 0;) {
        const auto at = on_blank(pins[i], blank);
        const double r = pins[i].diameter / 2;
        if (std::min({at.x, at.y, blank.width - at.x, blank.height - at.y}) < r)
            wrong(first_upper(pin_name(i)) + " does not lie in the blank.");
        else if (result.off[i] > PIN_OFF)
            wrong(first_upper(pin_name(i)) + " lands " + distance_text(result.off[i], model.units) + " from its hole");
    }
    if (!placed.part)
        return result;
    const auto part = part_on_blank(*placed.part, frame_of(*placed.blank, job.zero, job.setups[setup].flip), blank);
    const auto *bit = outline_bit(job);
    std::string struck;
    for (std::size_t i = 0; i < pins.size(); ++i) {
        const double free = away(part, on_blank(pins[i], blank)) - pins[i].diameter / 2;
        if (free < 0 && piece && in_part(*piece, {pins[i].x, pins[i].y}, pins[i].diameter / 2))
            result.notes.push_back(first_upper(pin_name(i)) + " stands in the part. Its hole stays there.");
        else if (bit && free < bit->width() + PIN_CLEAR - SAME) {
            struck += (struck.empty() ? "" : " and ") + pin_name(i);
            if (job.blank.kind == "margin")
                result.margin = std::max(result.margin.value_or(0), margin_beside(pins[i].diameter, bit->width(), model.units));
        }
    }
    if (result.margin && *result.margin <= job.blank.margin + SAME) {
        result.margin.reset();
        result.notes.push_back("The bit that cuts the outline would hit " + struck + ". Put the pins in anew, then they stand nearer to the edge.");
    } else if (!struck.empty())
        result.notes.push_back("The bit that cuts the outline is " + stock::length_text(bit->width(), model.units) + " wide and would hit " + struck + "." +
                               (result.margin ? " It keeps clear with a margin of " + margin_text(*result.margin, model.units) + ", or take a narrower bit." : " Take a larger blank or a narrower bit."));
    return result;
}

// trace: R-CAM-017.C8
double margin_beside(double diameter, double bit, Units units) { return rounded_up(PIN_WALL + diameter + PIN_CLEAR + bit, units); }

std::string margin_text(double margin, Units units) { return at_least_text(margin, units); }

// trace: R-CAM-017.C10
std::string pin_length_text(double thickness, Units units) {
    const double step = units == Units::mm ? 0.1 : 0.254;
    const double most = std::floor((PIN_BELOW + pin_height(thickness)) / step + 1e-6) * step; // hits_pin() counts on it
    return "Cut the pins to " + at_least_text(most, units) + " or shorter. A longer one stands in the way of the bit.";
}

std::string pin_problem(const Model &model, const Job &job, const Placed &placed) {
    for (std::size_t i = 0; i < job.setups.size(); ++i)
        if (const auto check = check_pins(model, job, i, placed, nullptr); !check.problem.empty())
            return "Setup " + job.setups[i].name + ": " + check.problem;
    return {};
}

// trace: R-CAM-017.C9, C10
std::string typed_pins_problem(const Model &model, const Job &job, std::size_t setup, const Placed &placed) {
    if (!placed.problem.empty() || !placed.blank)
        return {};
    const auto &pins = job.setups[setup].pins;
    const auto blank = footprint_of(*placed.blank, job.zero, job.setups[setup].flip);
    const auto part = part_on_blank(*placed.part, frame_of(*placed.blank, job.zero, job.setups[setup].flip), blank);
    const auto wall = stock::length_text(PIN_WALL, model.units == Units::mm ? model.units : Units::inch_decimals);
    std::optional<Workpiece> piece;
    for (const auto &each : job.setups)
        for (const auto &pin : each.pins)
            if (!pins.empty() && std::abs(pin.diameter - pins.front().diameter) > SAME)
                return "All pins of a job are drilled with one bit. Give them the same diameter.";
    for (std::size_t i = 0; i < pins.size(); ++i) {
        const auto name = first_upper(pin_name(i));
        const auto at = on_blank(pins[i], blank);
        const double r = pins[i].diameter / 2, edge = std::min({at.x, at.y, blank.width - at.x, blank.height - at.y}) - r;
        if (edge < 0)
            return name + " does not lie in the blank.";
        if (edge < PIN_WALL - SAME)
            return "The hole of " + pin_name(i) + " is too near to the edge of the blank. Leave at least " + wall + " between them.";
        if (away(part, at) >= r + PIN_WALL - SAME)
            continue;
        if (!piece)
            piece = workpiece_in(model, job, job.setups[setup]);
        const Point there{pins[i].x, pins[i].y};
        // A pin that somebody put into the part is meant; one that is only too near to its side is not.
        if (piece && in_part(*piece, there, r + PIN_WALL) && !in_part(*piece, there, r))
            return "The hole of " + pin_name(i) + " is too near to the part. Leave at least " + wall + " between them.";
    }
    return {};
}

std::string pin_place_text(const Pin &pin, const Footprint &blank, Turn turn, Units units) {
    const auto at = on_blank(pin, blank);
    const bool upright = turn == Turn::over_y;
    const double along = upright ? at.y : at.x, whole = upright ? blank.height : blank.width;
    const double off = std::abs(upright ? at.x - blank.width / 2 : at.y - blank.height / 2);
    const bool first = along <= whole / 2;
    auto text = stock::length_text(first ? along : whole - along, units) + " from the " + (upright ? (first ? "front" : "back") : (first ? "left" : "right")) + " edge";
    if (off > PIN_OFF / 2)
        text += ", " + distance_text(off, units) + " beside the axis";
    return text;
}

void carry_pins(Job &job, const Box &before, const Zero &zero_before, const Box &after) {
    // One in the middle stays in the middle; one in a margin stays as far from its edge.
    const auto moved = [](double at, double was, double is) { return at < was / 4 ? at : at > was * 3 / 4 ? is - (was - at) : at + (is - was) / 2; };
    for (auto &setup : job.setups) {
        const auto old = footprint_of(before, zero_before, setup.flip), now = footprint_of(after, job.zero, setup.flip);
        for (auto &pin : setup.pins) {
            const auto at = on_blank(pin, old);
            pin.x = now.low.x + moved(at.x, old.width, now.width);
            pin.y = now.low.y + moved(at.y, old.height, now.height);
        }
    }
}

bool settle_pin_drilling(Job &job, const std::string &id) {
    std::optional<double> diameter;
    for (const auto &setup : job.setups)
        for (const auto &pin : setup.pins)
            diameter = std::max(diameter.value_or(0), pin.diameter);
    std::optional<Operation> drilling;
    for (auto &setup : job.setups)
        std::erase_if(setup.operations, [&](Operation &one) {
            if (one.type != "pin_holes")
                return false;
            if (!drilling)
                drilling = std::move(one);
            return true;
        });
    if (!diameter)
        return false;
    const bool is_new = !drilling;
    if (is_new)
        drilling = Operation{.id = id, .name = "Pin holes", .type = "pin_holes", .geometry = {}, .tool = {}, .settings = {}};
    drilling->need.insert_or_assign("hole", json::Value{*diameter});
    auto &first = job.setups.front().operations;
    first.insert(first.begin(), *std::move(drilling));
    return is_new;
}

// trace: R-CAM-017.C7
void outline_last(const Model &model, Job &job) {
    std::vector<Operation> outlines;
    for (std::size_t i = 0; i + 1 < job.setups.size(); ++i) {
        auto &setup = job.setups[i];
        if (std::ranges::none_of(setup.operations, is_outline))
            continue;
        const auto piece = workpiece_in(model, job, setup);
        std::erase_if(setup.operations, [&](Operation &one) {
            if (!is_outline(one) || !frees_the_part(one, piece))
                return false;
            one.settings.erase("depth"); // it counted from the other side
            outlines.push_back(std::move(one));
            return true;
        });
    }
    std::ranges::move(outlines, std::back_inserter(job.setups.back().operations));
}

} // namespace core::cam
