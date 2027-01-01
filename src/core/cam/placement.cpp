#include "core/cam/placement.h"

#include "core/cam/machine.h"
#include "core/cam/project_board.h"
#include "core/eval/evaluator.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace core::cam {
namespace {

using kernel::Vec3;

/** Lengths that differ by less are the same (mm). */
constexpr double SAME = 1e-3;

constexpr std::array<double Vec3::*, 3> AXES{&Vec3::x, &Vec3::y, &Vec3::z};

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

const char *unit(Units units) { return units == Units::mm ? " mm" : " in"; }

/** The two sides of each axis as somebody in front of the machine names them. */
constexpr std::array<std::array<const char *, 2>, 3> SIDES{{{"on the left", "on the right"}, {"in front", "at the back"}, {"at the underside", "at the top"}}};
constexpr std::array<const char *, 3> ALONG{"along X (left to right)", "along Y (front to back)", "in the thickness"};

/** Why a blank does not hold all of a part, with each side and how much is missing there (R-CAM-002 C4); empty when it does. */
std::string shortfall(const Box &part, const Box &blank, bool centred, Units units) {
    std::string missing;
    const auto say = [&](double length, const char *where) {
        if (length > SAME)
            missing += (missing.empty() ? "" : ", ") + stock::length_text(length, units) + " " + where;
    };
    for (std::size_t i = 0; i < AXES.size(); ++i) {
        const auto axis = AXES[i];
        const double below = blank.low.*axis - part.low.*axis, above = part.high.*axis - blank.high.*axis;
        if (centred) {
            say(below + above, ALONG[i]);
        } else {
            say(below, SIDES[i][0]);
            say(above, SIDES[i][1]);
        }
    }
    return missing.empty() ? missing : "The part does not fit into the blank. Missing: " + missing + ".";
}

/** Why a piece cannot come from a stock; empty when it can. A size of 0 is not limited. */
std::string piece_problem(const stock::Entry &entry, double x, double y, Units units) {
    static constexpr std::array<std::string_view, 5> FLAT{"board", "sheet", "rough", "bar", "plate"};
    if (std::ranges::find(FLAT, entry.form) == FLAT.end())
        return entry.name + " is not flat. Choose a board, a sheet, a flat bar or a plate as the blank.";
    if (entry.actual.thickness <= 0)
        return "The thickness of " + entry.name + " is not known.";
    if (!(x > 0) || !(y > 0))
        return "Give the size of the piece along X and Y.";
    const auto within = [](double size, double limit) { return limit <= 0 || size <= limit + SAME; };
    const auto &have = entry.actual;
    if ((within(x, have.width) && within(y, have.length)) || (within(y, have.width) && within(x, have.length)))
        return {};
    return "A piece of " + size_text(x, y, units) + " cannot be cut from " + entry.name + ".";
}

std::string exact_size(double x, double y, Units units) {
    const double in = units == Units::mm ? 1 : 25.4;
    return stock::decimals(x / in) + " \xC3\x97 " + stock::decimals(y / in) + unit(units);
}

} // namespace

Cut cut_of(const Model &model, const std::string &body) {
    const auto whole = eval::plan_of(model);
    const auto *planned = eval::body_in(whole, body);
    if (!planned)
        return {.problem = "The body of this job is gone. Choose a body again."};
    if (!planned->merged_into.empty())
        return {.problem = "The body of this job was joined with another one. Choose a body again."};
    const auto results = eval::evaluate(eval::plan_of(model, body), {eval::shared_cache()});
    const auto *made = results ? results->body(body) : nullptr;
    if (!made || !made->up_to_date || !made->solid)
        return {.problem = "The body of this job cannot be built now. Repair it first."};
    if (made->solid->mesh)
        return {.problem = "This body has only triangles. A job needs a body with exact faces."};
    const auto size = kernel::bounding_box(made->solid->shape);
    if (!size)
        return {.problem = "The size of the body cannot be measured."};
    return {.box = {.low = size->low, .high = size->high}, .key = made->key.value_or(eval::Key{})};
}

Placed place(const Model &model, const std::string &body, const Blank &blank) {
    Placed result;
    const auto cut = cut_of(model, body);
    if (!cut.problem.empty()) {
        result.problem = cut.problem;
        return result;
    }
    const auto &part = cut.box;
    result.part = part;
    result.part_key = cut.key;
    // Copper is no part of the solid, and a simulation has to show it (R-CAM-038 C5).
    if (const auto board = board_revision(model, body); !board.empty())
        result.part_key = eval::Hasher{}.add(cut.key).add(std::string_view(board)).key();
    if (blank.kind == "margin") {
        if (blank.margin < 0) {
            result.problem = "The stock margin cannot be negative.";
            return result;
        }
        result.blank = Box{.low = {part.low.x - blank.margin, part.low.y - blank.margin, part.low.z}, .high = {part.high.x + blank.margin, part.high.y + blank.margin, part.high.z}};
        return result;
    }
    if (blank.kind == "item") {
        if (!blank.item) {
            result.problem = "Choose a stock from the library.";
            return result;
        }
        const auto entry = stock::entry_of(*blank.item);
        result.problem = piece_problem(entry, blank.along_x, blank.along_y, model.units);
        if (!result.problem.empty())
            return result;
        const double x = (part.low.x + part.high.x) / 2, y = (part.low.y + part.high.y) / 2;
        result.blank = Box{.low = {x - blank.along_x / 2, y - blank.along_y / 2, part.low.z}, .high = {x + blank.along_x / 2, y + blank.along_y / 2, part.low.z + entry.actual.thickness}};
    } else {
        if (blank.body.empty() || blank.body == body) {
            result.problem = "Choose another body as the blank.";
            return result;
        }
        const auto other = cut_of(model, blank.body);
        if (!other.problem.empty()) {
            result.problem = "The body that is the blank is gone or cannot be used. Choose the blank again.";
            return result;
        }
        result.blank = other.box;
    }
    result.problem = shortfall(part, *result.blank, blank.kind == "item", model.units);
    return result;
}

double usual_margin(Units units) { return units == Units::mm ? 10 : 12.7; }

std::string size_text(double x, double y, Units units) {
    return stock::plain_length(x, units) + " \xC3\x97 " + stock::plain_length(y, units) + unit(units);
}

std::string travel_text(double x, double y, Units units) {
    const double in = units == Units::mm ? 1 : 25.4;
    const auto one = [&](double length) { return stock::decimals(std::round(length / in * 10) / 10); };
    return one(x) + " \xC3\x97 " + one(y) + unit(units);
}

Reach reach_of(const Machine *machine) { return machine ? Reach{.x = machine->travel[0], .y = machine->travel[1]} : Reach{}; }

Fit fit_of(const Box &blank, const Reach &reach, const std::string &machine, Units units) {
    const auto size = blank.size();
    const auto over = [](double length, const std::optional<double> &limit) { return limit && length > *limit + SAME; };
    if (!over(size.x, reach.x) && !over(size.y, reach.y))
        return {.state = reach.x && reach.y ? Fit::State::fits : Fit::State::unknown};
    auto have = size_text(size.x, size.y, units);
    if (!reach.x || !reach.y) {
        const bool in_x = over(size.x, reach.x);
        return {.state = Fit::State::large,
                .text = "The blank is " + have + ". The " + machine + " can move " + stock::length_text(in_x ? *reach.x : *reach.y, units) + (in_x ? " along X." : " along Y.")};
    }
    auto can = travel_text(*reach.x, *reach.y, units);
    const auto looks_same = [&](double length, double limit) { return over(length, limit) && size_text(length, length, units) == travel_text(limit, limit, units); };
    if (looks_same(size.x, *reach.x) || looks_same(size.y, *reach.y)) { // 16 in on 406 mm
        have = exact_size(size.x, size.y, units);
        can = exact_size(*reach.x, *reach.y, units);
    }
    return {.state = Fit::State::large, .text = "The blank is " + have + ". The " + machine + " can move " + can + "."};
}

std::optional<std::string> zero_problem(const Box &blank, const Zero &zero) {
    if (!zero.at)
        return {};
    const auto size = blank.size();
    bool inside = true, touches = false;
    for (const auto axis : AXES) {
        const double at = (*zero.at).*axis;
        inside = inside && at >= -SAME && at <= size.*axis + SAME;
        touches = touches || std::abs(at) <= SAME || std::abs(at - size.*axis) <= SAME;
    }
    return inside && touches ? std::nullopt : std::optional<std::string>("The picked zero is not on the blank any more. Choose the zero again.");
}

Vec3 Frame::in_model(const Vec3 &point) const {
    return {origin.x + x.x * point.x + y.x * point.y + z.x * point.z, origin.y + x.y * point.x + y.y * point.y + z.y * point.z, origin.z + x.z * point.x + y.z * point.y + z.z * point.z};
}

Vec3 Frame::in_machine(const Vec3 &point) const {
    const Vec3 from{point.x - origin.x, point.y - origin.y, point.z - origin.z};
    return {dot(from, x), dot(from, y), dot(from, z)};
}

Frame frame_of(const Box &blank, const Zero &zero, std::string_view flip) {
    Frame frame;
    if (flip == "x") {
        frame.y = {0, -1, 0};
        frame.z = {0, 0, -1};
    } else if (flip == "y") {
        frame.x = {-1, 0, 0};
        frame.z = {0, 0, -1};
    }
    if (zero.at) {
        frame.origin = {blank.low.x + zero.at->x, blank.low.y + zero.at->y, blank.low.z + zero.at->z};
        return frame;
    }
    const auto size = blank.size();
    const auto has = [&](std::string_view word) { return zero.place.find(word) != std::string::npos; };
    // From the middle of the blank, along the axes of the machine; turning over does not move the middle.
    const double right = has("left") ? -size.x / 2 : has("right") ? size.x / 2 : 0;
    const double back = has("front") ? -size.y / 2 : has("back") ? size.y / 2 : 0;
    const double up = zero.top ? size.z / 2 : -size.z / 2;
    const auto along = [&](double Vec3::*axis) {
        return (blank.low.*axis + blank.high.*axis) / 2 + right * frame.x.*axis + back * frame.y.*axis + up * frame.z.*axis;
    };
    frame.origin = {along(&Vec3::x), along(&Vec3::y), along(&Vec3::z)};
    return frame;
}

Box box_in_model(const Box &box, const Frame &frame) {
    const auto a = frame.in_model(box.low), b = frame.in_model(box.high);
    return {.low = {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}, .high = {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}};
}

} // namespace core::cam
