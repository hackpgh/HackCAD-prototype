/**
 * @file
 * The joints of a model, moved one by one on a copy of it.
 */
#include "core/electronics/wire_travel.h"

#include "core/assembly/mates.h"
#include "core/assembly/solver.h"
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

namespace solver = assembly::solver;

/** The most places that the joints are brought to for one list. */
constexpr std::size_t MOST_TRIES = 4000;
constexpr double TURN_STEP = 5;
constexpr std::size_t WAY_STEPS = 12, MOST_STEPS = 144, ROUNDS = 3;
/** A distance that changes by less did not change, in mm. */
constexpr double SAME = 1e-6;

/** A free movement of a joint in one of the sub-assemblies, and the values to try. */
struct Movement {
    std::size_t held = 0;
    solver::Way way;
    double now = 0;
    std::vector<double> values;
    bool open = false; ///< It slides without a limit.
    std::string joint;
};

class Mechanism {
public:
    Mechanism(const Model &model, const std::function<bool()> &stop) : m_model(model), m_stop(stop) {
        for (const auto &parent : assembly::jointed(model)) {
            m_held.push_back(assembly::held(model, parent));
            const auto &links = m_held.back().assembly.links;
            for (std::size_t link = 0; link < links.size(); ++link)
                for (std::size_t freedom = 0; freedom < solver::freedoms(links[link].type).size(); ++freedom)
                    add({link, freedom});
        }
    }

    const std::vector<Movement> &movements() const { return m_movements; }

    /** Where all parts stand with the movements at values, by their number; nothing when the joints do not go there, or it is enough. */
    std::optional<Stances> at(const std::vector<std::pair<std::size_t, double>> &values) {
        if (m_tries >= MOST_TRIES || (m_stop && m_stop()))
            return std::nullopt;
        ++m_tries;
        auto model = m_model;
        for (std::size_t one = 0; one < m_held.size(); ++one) {
            std::vector<solver::Drive> drives;
            for (const auto &[number, value] : values)
                if (const auto &movement = m_movements[number]; movement.held == one)
                    drives.push_back({.link = movement.way.link, .freedom = movement.way.freedom, .value = value});
            if (drives.empty())
                continue;
            const auto solved = solver::drive(m_held[one].assembly, drives);
            if (!solved.holds)
                return std::nullopt;
            assembly::put(model, m_held[one], solved);
        }
        return stances(model);
    }

private:
    void add(const solver::Way &way) {
        const auto &held = m_held.back();
        const auto &link = held.assembly.links[way.link];
        Movement movement{.held = m_held.size() - 1, .way = way, .now = link.values[way.freedom], .values = {}, .open = false, .joint = {}};
        const bool turns = solver::is_turn(solver::freedoms(link.type)[way.freedom]);
        auto [lowest, highest] = link.ranges[way.freedom];
        const bool limited = std::isfinite(lowest) && std::isfinite(highest);
        if (!limited && turns) {
            lowest = std::isfinite(lowest) ? lowest : std::isfinite(highest) ? highest - 360 : movement.now - 180;
            highest = std::isfinite(highest) ? highest : lowest + 360;
        } else if (!limited) {
            movement.open = !limited_by_another(held.assembly, way);
            for (const double end : {lowest, highest})
                if (std::isfinite(end))
                    movement.values.push_back(end);
            if (const auto mate = assembly::find_mate(m_model, held.mates[way.link]))
                movement.joint = assembly::pair_words(m_model, *mate);
        }
        if (std::isfinite(lowest) && std::isfinite(highest)) {
            const auto steps = turns ? std::clamp<std::size_t>(static_cast<std::size_t>(std::ceil((highest - lowest) / TURN_STEP)), 1, MOST_STEPS) : WAY_STEPS;
            for (std::size_t step = 0; step <= steps; ++step)
                movement.values.push_back(lowest + (highest - lowest) * double(step) / double(steps));
        }
        m_movements.push_back(std::move(movement));
    }

    /** Whether a belt, gear or screw ties a way to a movement with limits. */
    static bool limited_by_another(const solver::Assembly &assembly, const solver::Way &way) {
        return std::ranges::any_of(solver::carried_by(assembly, way), [&](const solver::Carried &one) {
            const auto &range = assembly.links[one.way.link].ranges[one.way.freedom];
            return std::isfinite(range.lowest) && std::isfinite(range.highest);
        });
    }

    const Model &m_model;
    const std::function<bool()> &m_stop;
    std::vector<assembly::Held> m_held;
    std::vector<Movement> m_movements;
    std::size_t m_tries = 0;
};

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
