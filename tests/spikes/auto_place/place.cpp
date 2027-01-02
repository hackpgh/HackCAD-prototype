#include "spikes/auto_place/place.h"

#include "core/breadboard_circuits.h"
#include "spikes/auto_place/measure.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace auto_place {
namespace {

using breadboard_circuits::Dice;

constexpr double GRID = 0.5;            // Parts move by multiples of it, in mm.
constexpr double WARM = 20, COLD = 0.2; // How much worse a step may be at the start and at the end, in mm of airwire.
constexpr double PER_DEEP = 20;         // For each mm that two parts are too close.

// How a placement stands: first that it can be built, then what it costs.
struct Worth {
    std::size_t faults = 0;
    double cost = 0;
    bool operator<(const Worth &other) const { return faults != other.faults ? faults < other.faults : cost < other.cost; }
};

class Improver {
public:
    Improver(const Bench &bench, const Weights &weights, std::uint64_t seed) : m_bench(bench), m_weights(weights), m_dice(seed) {
        for (std::size_t i = 0; i < bench.items.size(); ++i)
            if (!bench.items[i].fixed)
                m_free.push_back(i);
    }

    Places scattered() {
        auto places = m_bench.start;
        for (const auto i : m_free)
            places[i] = anywhere(i);
        return places;
    }

    Places run(Places now, std::size_t steps) {
        auto worth = judge(now);
        auto best = now;
        auto least = worth;
        // Threshold accepting: a step that costs less than the threshold is taken. It sinks from WARM to COLD in 100 equal parts of a
        // straight line squared, which needs no function whose last digit differs between systems.
        for (std::size_t step = 0; step < steps && !m_free.empty(); ++step) {
            const double left = double(100 - (step * 100 / steps)) / 100;
            auto next = changed(now, left);
            const auto other = judge(next);
            if (other.cost - worth.cost > COLD + ((WARM - COLD) * left * left))
                continue;
            now = std::move(next);
            worth = other;
            if (worth < least) {
                best = now;
                least = worth;
            }
        }
        return best;
    }

private:
    const Bench &m_bench;
    const Weights &m_weights;
    Dice m_dice;
    std::vector<std::size_t> m_free;

    const Turned &turned(const Places &places, std::size_t i) const { return m_bench.items[i].turns[std::size_t(places[i].turn)]; }

    double between(double low, double high) { return low + (GRID * double(m_dice.below(std::size_t(std::max(0.0, std::floor((high - low) / GRID))) + 1))); }

    Place anywhere(std::size_t i) {
        const int turn = int(m_dice.below(4));
        const auto &part = m_bench.items[i].turns[std::size_t(turn)];
        const double x = m_bench.width / 2 - EDGE, y = m_bench.height / 2 - EDGE;
        const double across = between(-x - part.low.x, x - part.high.x), up = between(-y - part.low.y, y - part.high.y);
        return {{across, up}, turn};
    }

    Places changed(Places places, double left) {
        const auto i = m_free[m_dice.below(m_free.size())];
        const auto kind = m_dice.below(20);
        if (kind < 2)
            places[i] = anywhere(i);
        else if (kind < 5)
            places[i].turn = (places[i].turn + 1 + int(m_dice.below(3))) % 4;
        else if (kind < 8 && m_free.size() > 1)
            std::swap(places[i].at, places[m_free[m_dice.below(m_free.size())]].at);
        else {
            const double reach = GRID * std::floor(1 + (left * std::max(m_bench.width, m_bench.height) / 4 / GRID));
            places[i].at.x += between(-reach, reach);
            places[i].at.y += between(-reach, reach);
        }
        return places;
    }

    Worth judge(const Places &places) const {
        const auto wires = airwires(m_bench, places);
        Worth worth{.cost = length(wires) + (m_weights.crossing * double(crossings(wires)))};
        // `deep`: how much two things are into one another, below 0 when they are apart; they must have `least` and should have `wanted`.
        const auto pay = [&](double deep, double least, double wanted) {
            if (deep > -wanted)
                worth.cost += m_weights.overlap + (PER_DEEP * (deep + wanted));
            if (deep > 1e-9 - least)
                ++worth.faults;
        };
        const double x = m_bench.width / 2 - EDGE, y = m_bench.height / 2 - EDGE;
        for (std::size_t i = 0; i < places.size(); ++i) {
            const auto &part = turned(places, i);
            const auto at = places[i].at;
            if (!m_bench.items[i].fixed) {
                const double over = std::max({-x - at.x - part.low.x, at.x + part.high.x - x, -y - at.y - part.low.y, at.y + part.high.y - y});
                pay(over, 0, 0);
                if (m_bench.items[i].role == Role::edge)
                    worth.cost += m_weights.role * std::max(0.0, -over);
                else if (m_bench.items[i].role == Role::centre)
                    worth.cost += m_weights.role * std::sqrt((at.x * at.x) + (at.y * at.y));
            }
            for (std::size_t j = i + 1; j < places.size(); ++j) {
                if (m_bench.items[i].fixed && m_bench.items[j].fixed)
                    continue;
                const auto &other = turned(places, j);
                const double dx = std::min(at.x + part.high.x, places[j].at.x + other.high.x) - std::max(at.x + part.low.x, places[j].at.x + other.low.x);
                const double dy = std::min(at.y + part.high.y, places[j].at.y + other.high.y) - std::max(at.y + part.low.y, places[j].at.y + other.low.y);
                pay(std::min(dx, dy), CLEARANCE, m_weights.gap);
            }
        }
        return worth;
    }
};

} // namespace

std::string_view name_of(Method method) {
    return method == Method::as_is ? "as it is" : method == Method::improved ? "improved" : "scattered";
}

Places place(const Bench &bench, Method method, const Weights &weights, std::uint64_t seed, std::size_t steps) {
    if (method == Method::as_is)
        return bench.start;
    Improver improver(bench, weights, seed);
    return improver.run(method == Method::improved ? bench.start : improver.scattered(), steps);
}

} // namespace auto_place
