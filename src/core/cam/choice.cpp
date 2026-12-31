#include "core/cam/choice.h"

#include "core/cam/hole_path.h"
#include "core/json_fields.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

constexpr double CLOSE = 1e-6;       ///< In mm: two lengths that were worked out in different ways.
constexpr double SAME_HOLE = 0.02;   ///< In mm: a size that was typed rounded is still that of its drill, but 13/64 in is not a #7.
constexpr double SAME_ANGLE = 0.01;  ///< In degrees.
constexpr double FINE_LINE = 0.6;    ///< In mm (R-CAM-006 C4).
constexpr double FINE_ANGLE = 60;    ///< In degrees (C4).

/** The types of bits that cut one kind of operation. */
struct Suits {
    std::string_view operation;
    std::array<std::string_view, 3> types;
};
constexpr std::array<Suits, 16> SUITS{{{"face", {"surfacing", "flat"}},
                                       {"pocket", {"flat"}},
                                       {"contour", {"flat"}},
                                       {"outline", {"flat"}},
                                       {"bore", {"flat"}},
                                       {"drill", {"drill"}},
                                       {"pin_holes", {"drill"}},
                                       {"peck_drill", {"drill"}},
                                       {"spot", {"drill", "v_bit"}},
                                       {"tap", {"tap"}},
                                       {"countersink", {"countersink"}},
                                       {"engrave", {"v_bit"}},
                                       {"v_carve", {"v_bit"}},
                                       {"relief_rough", {"flat", "ball", "bull_nose"}},
                                       {"relief_finish", {"ball", "tapered_ball"}},
                                       {"isolation", {"v_bit"}}}};

std::vector<std::string_view> types_for(const std::string &operation) {
    std::vector<std::string_view> result;
    if (const auto found = std::ranges::find(SUITS, operation, &Suits::operation); found != SUITS.end())
        for (const auto type : found->types)
            if (!type.empty())
                result.push_back(type);
    return result;
}

/** The types that are as wide at their end as they are said to be, or cut that wide a groove. */
bool cuts_corners(const Bit &bit) { return bit.type == "flat" || bit.type == "ball" || bit.type == "bull_nose" || bit.type == "surfacing"; }

} // namespace

bool is_drilling(const Need &need) { return need.type == "drill" || need.type == "peck_drill" || need.type == "pin_holes"; }

namespace {

/** Whether a bore comes after the drill, so that a narrower one will do too. */
bool is_before_bore(const Need &need) { return is_drilling(need) && need.hole && need.narrowest; }

/** The widest bit that gets into every place and corner. */
std::optional<double> widest(const Need &need) {
    if (is_drilling(need)) // a flat bit goes round in the hole and needs some room for it
        return need.hole ? std::optional(*need.hole - 2 * SPRING - 0.01) : std::nullopt;
    std::optional<double> result = need.narrowest;
    if (need.corner)
        result = std::min(result.value_or(2 * *need.corner), 2 * *need.corner);
    return result;
}

/** How deep a bit can go: a shank wider than the cutter would rub in what the cutter made. */
double depth_of(const Bit &bit, const Need &need) {
    // Only a pocket and a contour are cut in passes with room above them; a drill or a cone has material all around it.
    const bool sideways = need.type == "pocket" || need.type == "contour" || need.type == "outline" || need.type.starts_with("relief");
    return bit.mm(bit.shank > bit.diameter || !sideways ? bit.cutting_length : bit.reach);
}

std::optional<std::string> too_short(const Bit &bit, const Need &need, Units units) {
    if (!need.depth || depth_of(bit, need) >= *need.depth - CLOSE)
        return {};
    return "It reaches only " + stock::length_text(depth_of(bit, need), units) + " deep, and this cut goes " + stock::length_text(*need.depth, units) + " deep from the top of the blank.";
}

/** The number a member can feel: two decimals of an inch or a millimetre, three when that would read as nothing. */
std::string about(double length, Units units) {
    const bool metric = units == Units::mm;
    const double value = metric ? length : length / 25.4;
    char text[48];
    std::snprintf(text, sizeof text, value < 0.005 ? "%.3f %s" : "%.2f %s", value, metric ? "mm" : "in");
    return text;
}

std::string degrees(double angle) { return stock::decimals(angle) + "\xC2\xB0"; }

/** The hole of a cut: by the name of its drill, but a tap by its thread's diameter. */
std::string hole_text(const Need &need, Units units) { return need.type == "tap" ? stock::length_text(*need.hole, units) : drill_text(*need.hole, units); }

/** How far a screw head stands out in a cone that is flatter than its own: it rests on the edge of the hole (R-CAM-008 C5). */
double proud(double head, double hole, double wanted, double given) {
    const auto slope = [](double angle) { return 1 / std::tan(angle / 2 * std::numbers::pi / 180); };
    return (head - hole) / 2 * (slope(wanted) - slope(given));
}

std::optional<Substitute> instead_of_countersink(const Bit &bit, const Need &need, Units units) {
    if ((bit.type != "v_bit" && bit.type != "countersink") || !bit.angle || !need.angle || !need.head)
        return {};
    if (bit.width() < *need.head - CLOSE) // it cannot make the whole cone
        return {};
    const auto effect = std::max(0.0, proud(*need.head, need.hole.value_or(0), *need.angle, *bit.angle));
    const auto name = "A " + degrees(*bit.angle) + " " + word_for(BIT_TYPES, bit.type);
    return Substitute{&bit, effect, effect < 0.001 ? name + " cuts the same cone: the screw head sits 0 " + (units == Units::mm ? "mm" : "in") + " proud." : name + " leaves the screw head about " + about(effect, units) + " proud."};
}

std::optional<Substitute> instead_of_flat(const Bit &bit, const Need &need, Units units) {
    if (bit.type != "flat")
        return {};
    const double corner = need.corner ? std::max(0.0, bit.width() / 2 - *need.corner) : 0;
    if (corner <= CLOSE)
        return Substitute{&bit, 0, "It cuts the same shape, " + size_text(bit, bit.diameter) + " wide at a time."};
    const double left = corner * (std::numbers::sqrt2 - 1);
    return Substitute{&bit, left, "It is too wide for the inside corners: about " + about(left, units) + " of material stays in each."};
}

// trace: R-CAM-013.C9
std::optional<Substitute> instead_of_drill(const Bit &bit, const Need &need) {
    if (bit.type != "flat" || !need.hole)
        return {};
    return Substitute{&bit, 0, "It cuts the hole round and round, to the width that is drawn. It is " + size_text(bit, bit.diameter) + " wide."};
}

/** The flute style that an operation is best cut with (R-CAM-006 C3): 0 for the best, 1 for any other. */
int flute_rank(const Bit &bit, const Need &need) {
    if (need.type == "pocket")
        return bit.flute == "upcut" ? 0 : 1;
    if ((need.type == "contour" || need.type == "outline") && need.sheet)
        return bit.flute == "compression" || bit.flute == "downcut" ? 0 : 1;
    return 0;
}

bool is_fine(const Need &need) { return need.type == "engrave" && need.line && *need.line <= FINE_LINE + CLOSE; }

bool has_fine_tip(const Bit &bit) { return bit.angle && std::abs(*bit.angle - FINE_ANGLE) < SAME_ANGLE; }

/** Why this bit is the best: the limit that decided, in one sentence. */
std::string reason_for(const Bit &bit, const Need &need, Units units) {
    const auto length = [&](double value) { return stock::length_text(value, units); };
    std::string reason;
    if (is_fine(need) && has_fine_tip(bit))
        return "Lines " + length(*need.line) + " wide need a fine tip, and " + degrees(FINE_ANGLE) + " is the one for lines this thin.";
    if (need.type == "countersink")
        return "It has the " + degrees(need.angle.value_or(*bit.angle)) + " of the screw head.";
    if (is_before_bore(need))
        return "It is the widest drill that leaves something for the bore.";
    if (need.type == "spot")
        return "Its point marks the middle of the hole.";
    if (need.hole && (bit.type == "drill" || bit.type == "tap"))
        return "It has the size of the hole, " + hole_text(need, units) + ".";
    const auto most = widest(need);
    if (most && need.corner && 2 * *need.corner <= *most + CLOSE)
        reason = "It is the largest bit that cuts the inside corners of " + length(*need.corner) + " radius";
    else if (most)
        reason = "It is the largest bit that fits the narrowest place, " + length(*need.narrowest) + " wide";
    else if (bit.angle)
        reason = "It is the largest one with a pointed tip";
    else
        reason = "It is the largest bit for this cut";
    if (need.depth)
        reason += ", and it reaches the depth of " + length(*need.depth);
    if (flute_rank(bit, need) == 0 && need.type == "pocket")
        reason += "; upcut flutes lift the chips out";
    else if (flute_rank(bit, need) == 0 && need.sheet && !bit.flute.empty() && (need.type == "contour" || need.type == "outline"))
        reason += "; " + bit.flute + " flutes keep the top of the sheet clean";
    return reason + ".";
}

} // namespace

Need need_of(const std::string &type, const json::Object &need, const json::Object &settings, std::string material, bool sheet) {
    const auto number = [](const json::Object &object, const char *name) -> std::optional<double> {
        const auto found = object.find(name);
        const auto *value = found == object.end() ? nullptr : found->second.as<double>();
        return value ? std::optional(*value) : std::nullopt;
    };
    return {.type = type,
            .narrowest = number(need, "narrowest"),
            .corner = number(need, "corner"),
            .depth = number(settings, "depth"),
            .line = number(need, "line"),
            .hole = number(need, "hole"),
            .head = number(need, "head"),
            .angle = number(need, "angle"),
            .material = std::move(material),
            .sheet = sheet,
            .accepted = number(settings, "acceptedDifference").value_or(0)};
}

// trace: R-CAM-006.C1
std::optional<std::string> unsuited(const Bit &bit, const Need &need, Units units) {
    const auto types = types_for(need.type);
    if (std::ranges::find(types, bit.type) == types.end())
        return "A " + word_for(BIT_TYPES, bit.type) + " bit is not one for this cut.";
    if (auto problem = too_short(bit, need, units))
        return problem;
    if (const auto most = widest(need); most && cuts_corners(bit) && bit.width() > *most + CLOSE)
        return "It is wider than " + stock::length_text(*most, units) + ", the most that fits here.";
    if (need.hole && (bit.type == "drill" || bit.type == "tap") && need.type != "spot" && (is_before_bore(need) ? bit.width() < *need.narrowest - CLOSE || bit.width() > *need.hole + CLOSE : std::abs(bit.width() - *need.hole) > SAME_HOLE))
        return is_before_bore(need) ? "It is not from " + stock::length_text(*need.narrowest, units) + " to " + stock::length_text(*need.hole, units) + " wide. A bore follows this drill." : "It is not " + hole_text(need, units) + " wide, as the hole.";
    if (need.angle && bit.angle && std::abs(*bit.angle - *need.angle) > SAME_ANGLE)
        return "Its angle is not " + degrees(*need.angle) + ".";
    if (need.type == "countersink" && need.head && bit.width() < *need.head - CLOSE)
        return "It is narrower than the screw head, " + stock::length_text(*need.head, units) + ".";
    return {};
}

// trace: R-CAM-008.C3
std::optional<std::string> harm_of(const Bit &bit, const Need &need, Units units) {
    if (auto problem = too_short(bit, need, units))
        return problem;
    if (is_drilling(need) && cuts_corners(bit) && need.hole && bit.width() > *widest(need) + CLOSE)
        return "It is too wide to go round in the hole, " + hole_text(need, units) + ".";
    if (need.narrowest && !is_drilling(need) && cuts_corners(bit) && bit.width() > *need.narrowest + CLOSE)
        return "It is wider than the narrowest place, " + stock::length_text(*need.narrowest, units) + ".";
    if (need.hole && need.type != "countersink" && need.type != "spot" && (bit.type == "drill" || bit.type == "tap") && bit.width() > *need.hole + (is_before_bore(need) ? CLOSE : std::max(DRILL_DIFFERENCE, need.accepted) + CLOSE))
        return "It is wider than the hole, " + hole_text(need, units) + ".";
    if (need.type == "countersink" && need.angle && bit.angle && *bit.angle < *need.angle - SAME_ANGLE)
        return "Its cone is steeper than the screw head and would cut below it.";
    return {};
}

double difference_of(const Bit &drill, double hole) { return std::round((drill.width() - hole) * 1e4) / 1e4; }

std::string difference_text(const Bit &drill, double hole, Units units) {
    const double difference = difference_of(drill, hole);
    return "The hole is " + stock::length_text(hole, units) + " wide and this drill " + stock::length_text(drill.width(), units) + ": " + stock::length_text(std::abs(difference), units) +
           (difference > 0 ? " too wide." : " too narrow.");
}

// trace: R-CAM-006.C2, R-CAM-006.C3, R-CAM-006.C4, R-CAM-006.C7
std::optional<Choice> best_bit(const std::vector<Bit> &bits, const Need &need, const std::vector<std::string> &used, bool owned, Units units) {
    std::vector<const Bit *> suited;
    for (const auto &bit : bits)
        if (bit.owned() == owned && !unsuited(bit, need, units))
            suited.push_back(&bit);
    if (suited.empty())
        return {};
    const auto rank = [&](const Bit *bit) {
        const auto cutting = bit->cutting.find(need.material);
        const bool numbers = need.material.empty() || (cutting != bit->cutting.end() && cutting->second.chip_load);
        return std::tuple(is_fine(need) && !has_fine_tip(*bit), flute_rank(*bit, need), -bit->width(), std::ranges::find(used, bit->id) == used.end(), !numbers, std::string_view(bit->drawer));
    };
    const auto *best = *std::ranges::min_element(suited, {}, rank);
    return Choice{best, reason_for(*best, need, units)};
}

// trace: R-CAM-006.C6
std::string needed_text(const Need &need, Units units) {
    const auto types = types_for(need.type);
    if (types.empty())
        return "No suitable bit in the space library.";
    std::string text = need.angle ? "No " + degrees(*need.angle) + " " : "No ";
    text += word_for(BIT_TYPES, types.front());
    if (types.front() != "countersink" && types.front() != "drill" && types.front() != "tap" && types.front() != "v_bit")
        text += " bit";
    if (const auto most = widest(need); most && (types.front() == "flat" || types.front() == "ball"))
        text += " at most " + stock::length_text(*most, units) + " wide";
    else if (is_before_bore(need))
        text += " from " + stock::length_text(*need.narrowest, units) + " to " + stock::length_text(*need.hole, units) + " wide";
    else if (need.hole && (types.front() == "drill" || types.front() == "tap"))
        text += " of " + hole_text(need, units);
    else if (need.type == "countersink" && need.head)
        text += " at least " + stock::length_text(*need.head, units) + " wide";
    if (need.depth)
        text += " that reaches at least " + stock::length_text(*need.depth, units);
    return text + " in the space library.";
}

// trace: R-CAM-008.C3, R-CAM-008.C4, R-CAM-008.C5
std::vector<Substitute> substitutes(const std::vector<Bit> &bits, const Need &need, Units units) {
    const auto types = types_for(need.type);
    const bool flat = std::ranges::find(types, "flat") != types.end();
    std::vector<Substitute> result;
    for (const auto &bit : bits) {
        if (!bit.owned() || harm_of(bit, need, units))
            continue;
        if (auto one = need.type == "countersink" ? instead_of_countersink(bit, need, units) : is_drilling(need) ? instead_of_drill(bit, need) : flat ? instead_of_flat(bit, need, units) : std::nullopt)
            result.push_back(*std::move(one));
    }
    std::ranges::stable_sort(result, {}, [](const Substitute &one) { return std::tuple(one.effect, -one.bit->width()); });
    return result;
}

} // namespace core::cam
