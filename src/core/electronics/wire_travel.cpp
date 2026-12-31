/**
 * @file
 * The joints of a model, moved one by one on a copy of it.
 */
#include "core/electronics/wire_travel.h"

#include "core/electronics/mechanism.h"
#include "core/electronics/wire_length.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

constexpr std::size_t ROUNDS = 3;
/** A distance that changes by less did not change, in mm. */
constexpr double SAME = 1e-6;

double apart(const Travel &travel, const Stances &stances) { return straight(stances.of(travel.from), stances.of(travel.to)).length; }

/** What one travel is moved by, and where it was longest. */
struct Search {
    std::vector<std::size_t> by;
    std::vector<std::pair<std::size_t, double>> best;
};

} // namespace

void reckon(const Model &model, const Stances &now, std::vector<Travel> &travels, const std::function<bool()> &stop) {
    if (travels.empty())
        return;
    std::vector<double> present;
    for (auto &travel : travels)
        present.push_back(travel.longest = apart(travel, now));
    Mechanism mechanism(model, stop);
    std::vector<Search> searches(travels.size());
    for (std::size_t number = 0; number < mechanism.movements().size(); ++number) {
        const auto &movement = mechanism.movements()[number];
        auto values = movement.values;
        if (movement.open) // to see whom it moves
            values.insert(values.begin(), movement.now + 1);
        std::vector<bool> moved(travels.size(), false);
        for (std::size_t i = 0; i < values.size(); ++i) {
            const auto there = mechanism.at({{number, values[i]}});
            if (!there)
                continue;
            for (std::size_t one = 0; one < travels.size(); ++one) {
                auto &travel = travels[one];
                const double way = apart(travel, *there);
                if (std::abs(way - present[one]) > SAME && !moved[one]) {
                    moved[one] = travel.moves = true;
                    searches[one].by.push_back(number);
                    if (movement.open)
                        travel.open_ended.push_back(movement.joint);
                }
                if (way > travel.longest + SAME && !(movement.open && i == 0)) {
                    travel.longest = way;
                    searches[one].best = {{number, values[i]}};
                }
            }
        }
    }
    for (std::size_t one = 0; one < travels.size(); ++one) {
        auto &[by, best] = searches[one];
        for (std::size_t round = 0; by.size() > 1 && round < ROUNDS; ++round) {
            const double before = travels[one].longest;
            for (const auto number : by)
                for (const double value : mechanism.movements()[number].values) {
                    auto trial = best;
                    std::erase_if(trial, [&](const auto &set) { return set.first == number; });
                    trial.emplace_back(number, value);
                    const auto there = mechanism.at(trial);
                    if (!there)
                        continue;
                    if (const double way = apart(travels[one], *there); way > travels[one].longest + SAME) {
                        travels[one].longest = way;
                        best = std::move(trial);
                    }
                }
            if (travels[one].longest <= before + SAME)
                break;
        }
    }
}

} // namespace core::electronics
