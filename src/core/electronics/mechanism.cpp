#include "core/electronics/mechanism.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

namespace solver = assembly::solver;

/** The most places that the joints are brought to for one list. */
constexpr std::size_t MOST_TRIES = 4000;
constexpr double TURN_STEP = 5;
constexpr std::size_t WAY_STEPS = 12, MOST_STEPS = 144;

/** Whether a belt, gear or screw ties a way to a movement with limits. */
bool limited_by_another(const solver::Assembly &assembly, const solver::Way &way) {
    return std::ranges::any_of(solver::carried_by(assembly, way), [&](const solver::Carried &one) {
        const auto &range = assembly.links[one.way.link].ranges[one.way.freedom];
        return std::isfinite(range.lowest) && std::isfinite(range.highest);
    });
}

} // namespace

Mechanism::Mechanism(const Model &model, const std::function<bool()> &stop) : m_model(model), m_stop(stop) {
    for (const auto &parent : assembly::jointed(model)) {
        m_held.push_back(assembly::held(model, parent));
        const auto &links = m_held.back().assembly.links;
        for (std::size_t link = 0; link < m_held.back().mates.size(); ++link) // those of placings have no movement of their own
            for (std::size_t freedom = 0; freedom < solver::freedoms(links[link].type).size(); ++freedom)
                add({link, freedom});
    }
}

std::optional<Model> Mechanism::moved(const std::vector<std::pair<std::size_t, double>> &values) {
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
    return model;
}

std::optional<Stances> Mechanism::at(const std::vector<std::pair<std::size_t, double>> &values) {
    const auto model = moved(values);
    return model ? std::optional(stances(*model)) : std::nullopt;
}

void Mechanism::add(const solver::Way &way) {
    const auto &held = m_held.back();
    const auto &link = held.assembly.links[way.link];
    Movement movement{.held = m_held.size() - 1, .way = way, .now = link.values[way.freedom], .values = {}, .open = false, .turns = solver::is_turn(solver::freedoms(link.type)[way.freedom]), .limited = false, .joint = {}};
    if (const auto mate = assembly::find_mate(m_model, held.mates[way.link]))
        movement.joint = assembly::pair_words(m_model, *mate);
    const bool turns = movement.turns;
    auto [lowest, highest] = link.ranges[way.freedom];
    const bool limited = movement.limited = std::isfinite(lowest) && std::isfinite(highest);
    if (!limited && turns) {
        lowest = std::isfinite(lowest) ? lowest : std::isfinite(highest) ? highest - 360 : movement.now - 180;
        highest = std::isfinite(highest) ? highest : lowest + 360;
    } else if (!limited) {
        movement.open = !limited_by_another(held.assembly, way);
        for (const double end : {lowest, highest})
            if (std::isfinite(end))
                movement.values.push_back(end);
    }
    if (std::isfinite(lowest) && std::isfinite(highest)) {
        const auto steps = turns ? std::clamp<std::size_t>(static_cast<std::size_t>(std::ceil((highest - lowest) / TURN_STEP)), 1, MOST_STEPS) : WAY_STEPS;
        for (std::size_t step = 0; step <= steps; ++step)
            movement.values.push_back(lowest + (highest - lowest) * double(step) / double(steps));
    }
    m_movements.push_back(std::move(movement));
}

} // namespace core::electronics
