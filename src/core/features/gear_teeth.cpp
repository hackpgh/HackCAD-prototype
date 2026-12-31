#include "core/features/gear_teeth.h"

#include "core/features/fits.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

namespace features::gear {
namespace {

/** The whole number of teeth that both gears have at a distance; nothing when the teeth do not meet there. */
std::optional<int> sum_at(double distance, double module) {
    const double sum = std::round(2 * distance / module);
    if (std::abs(sum * module / 2 - distance) > SAME_DISTANCE || sum < 2 * LEAST_TEETH || sum > 2 * MOST_TEETH)
        return std::nullopt;
    return static_cast<int>(sum);
}

bool allowed(const Pair &pair) {
    return pair.pinion >= LEAST_TEETH && pair.gear >= pair.pinion && pair.gear <= MOST_TEETH && pair.ratio() <= MOST_RATIO + 1e-9;
}

/** Pairs at a distance, the nearest to a ratio first; of two that are as near the one with the larger pinion. */
std::vector<Pair> pairs_at(const Wish &wish, double module, double ratio) {
    std::vector<Pair> all;
    const auto sum = sum_at(*wish.distance, module);
    if (!sum)
        return all;
    for (int pinion = *sum / 2; pinion >= LEAST_TEETH; --pinion)
        if (const Pair pair{pinion, *sum - pinion, module, wish.angle, wish.backlash}; allowed(pair))
            all.push_back(pair);
    std::ranges::stable_sort(all, {}, [&](const Pair &pair) { return std::round(std::abs(pair.ratio() - ratio) * 1e9); });
    return all;
}

/** The pair for free shafts: the first exact one from FIRST_TEETH up, else the first that reads the same, else the nearest. */
Pair free_pair(const Wish &wish, double ratio) {
    constexpr int LAST_TEETH = 60;
    std::optional<Pair> same, nearest;
    double least = 0;
    for (int pinion = FIRST_TEETH; pinion <= LAST_TEETH; ++pinion) {
        const double wanted = pinion * ratio, whole = std::round(wanted);
        if (whole > MOST_TEETH)
            break;
        const Pair pair{pinion, static_cast<int>(whole), wish.module, wish.angle, wish.backlash};
        if (std::abs(wanted - whole) < 1e-6)
            return pair;
        const double off = std::abs(pair.ratio() - ratio);
        if (!same && off < SAME_RATIO)
            same = pair;
        if (!nearest || off < least - 1e-9) {
            nearest = pair;
            least = off;
        }
    }
    return same ? *same : nearest.value_or(Pair{FIRST_TEETH, MOST_TEETH, wish.module, wish.angle, wish.backlash});
}

/** What fits between fixed shafts instead: the two nearest ratios at this tooth size, and the other sizes that give the ratio. */
std::vector<Pair> offers_at(const Wish &wish, double ratio) {
    auto offers = pairs_at(wish, wish.module, ratio);
    offers.resize(std::min<std::size_t>(offers.size(), 2));
    const bool none = offers.empty();
    for (const auto &preset : PRESETS) {
        if (std::abs(preset.module - wish.module) < 1e-9)
            continue;
        if (const auto others = pairs_at(wish, preset.module, ratio); !others.empty() && (none || std::abs(others.front().ratio() - ratio) < SAME_RATIO))
            offers.push_back(others.front());
    }
    if (none) { // a tooth size of its own always fits, as near to the picked one as whole teeth come
        const int sum = static_cast<int>(std::round(2 * *wish.distance / wish.module));
        const int pinion = static_cast<int>(std::round(sum / (1 + ratio)));
        const Pair own{pinion, sum - pinion, sum > 0 ? 2 * *wish.distance / sum : 0, wish.angle, wish.backlash};
        if (allowed(own) && own.module >= LEAST_MODULE && own.module <= MOST_MODULE)
            offers.push_back(own);
    }
    return offers;
}

std::string teeth_problem(const Wish &wish, int teeth) { return problem_of({teeth, wish.module, wish.angle, wish.backlash}); }

} // namespace

const Preset *preset_of(double module) {
    const auto found = std::ranges::find_if(PRESETS, [&](const auto &one) { return std::abs(one.module - module) < 1e-9; });
    return found == PRESETS.end() ? nullptr : &*found;
}

std::string ratio_text(double ratio, int digits) {
    char text[32];
    std::snprintf(text, sizeof text, "%.*f", digits, ratio);
    std::string all = text;
    all.erase(all.find_last_not_of('0') + 1);
    if (all.back() == '.')
        all.pop_back();
    return all + " : 1";
}

Choice choose(const Wish &wish) {
    Choice choice;
    choice.asked = wish.teeth ? static_cast<double>((*wish.teeth)[1]) / std::max(1, (*wish.teeth)[0]) : wish.ratio.value_or(3);
    if (wish.teeth)
        for (const int teeth : *wish.teeth)
            if (choice.problem = teeth_problem(wish, teeth); !choice.problem.empty())
                return choice;
    if (choice.problem = teeth_problem(wish, FIRST_TEETH); !choice.problem.empty())
        return choice;
    if (!(choice.asked >= LEAST_RATIO - 1e-9 && choice.asked <= MOST_RATIO + 1e-9)) {
        choice.problem = "The ratio can be from 1 : 1 to 10 : 1. For more, put a second pair behind the first.";
        return choice;
    }
    if (!wish.distance) {
        choice.pair = wish.teeth ? Pair{(*wish.teeth)[0], (*wish.teeth)[1], wish.module, wish.angle, wish.backlash} : free_pair(wish, choice.asked);
        return choice;
    }
    if (wish.teeth) {
        const Pair pair{(*wish.teeth)[0], (*wish.teeth)[1], wish.module, wish.angle, wish.backlash};
        if (std::abs(pair.distance() - *wish.distance) <= SAME_DISTANCE)
            choice.pair = pair;
    } else if (const auto all = pairs_at(wish, wish.module, choice.asked); !all.empty() && std::abs(all.front().ratio() - choice.asked) < SAME_RATIO) {
        choice.pair = all.front();
    }
    if (choice.pair)
        return choice;
    choice.offers = offers_at(wish, choice.asked);
    choice.problem = "No whole teeth of this size give " + ratio_text(choice.asked) + " between shafts " + number_text(*wish.distance) + " mm apart.";
    if (choice.offers.empty())
        choice.problem += " Move the shafts, or pick another ratio.";
    return choice;
}

double line_width(double nozzle) { return nozzle * 1.125; }

int least_teeth(double module, double angle, double backlash, double nozzle) {
    int count = LEAST_TEETH;
    while (count < MOST_TEETH && tip_width({count, module, angle, backlash}) < line_width(nozzle))
        ++count;
    return count;
}

std::vector<std::string> remarks(const Pair &pair, double nozzle) {
    std::vector<std::string> all;
    const double line = line_width(nozzle);
    const double tip = std::min(tip_width(pair.small_one()), tip_width(pair.large_one()));
    if (tip < line)
        all.push_back("The tips of the teeth are " + number_text(std::round(tip * 100) / 100) + " mm wide, less than one line of the printer (" +
                      number_text(std::round(line * 100) / 100) + " mm): they print rounded. Pick a larger tooth size.");
    const double contact = contact_ratio(pair.small_one(), pair.large_one(), pair.distance());
    if (contact < 1)
        all.emplace_back("The next pair of teeth meets only after the last one has let go: these gears will jerk. Take more teeth for the pinion.");
    else if (contact < 1.2)
        all.emplace_back("Hardly more than one pair of teeth carries at a time, so these gears run less smoothly. More teeth on the pinion help.");
    if (is_undercut(pair.small_one()))
        all.push_back("With " + std::to_string(pair.pinion) + " teeth the feet of the pinion's teeth are cut thinner so that they pass the large gear. They carry less.");
    return all;
}

double pinion_turn(int pinion, int gear, double direction) {
    const double turn = direction + 180 - 360.0 / pinion * (0.5 - direction * gear / 360);
    return std::remainder(turn, 360.0 / pinion); // the teeth are alike, so the least turn does
}

} // namespace features::gear
