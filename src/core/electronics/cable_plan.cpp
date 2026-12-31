#include "core/electronics/cable_plan.h"

#include "core/assembly/instances.h"
#include "core/assembly/scene.h"
#include "core/electronics/wire_length.h"
#include "core/electronics/wire_list.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using Stop = std::function<bool()>;
using Parts = std::pair<std::string, std::string>;

/** A place that changes by less did not move, in mm. */
constexpr double SAME = 1e-6;
/** The longest way of a place from the pin that is looked at, to see a part turn about its pin. */
constexpr double ARM = 100;

Parts parts_of(std::string_view from, std::string_view to) {
    Parts parts{designator_of(from), designator_of(to)};
    if (parts.second < parts.first)
        std::swap(parts.first, parts.second);
    return parts;
}

/** Where the part of one place stands, seen from that of another: three points tell a motion. */
std::vector<kernel::Vec3> seen(const PinPlace &from, const PinPlace &to, const Stances &stand) {
    const auto found = stand.at.find(from.part);
    const auto back = assembly::back(found == stand.at.end() ? kernel::Motion{} : found->second);
    std::vector<kernel::Vec3> points;
    for (const auto &by : {kernel::Vec3{}, kernel::Vec3{ARM, 0, 0}, kernel::Vec3{0, ARM, 0}})
        points.push_back(kernel::applied(back, stand.of({.part = to.part, .host = {}, .at = assembly::add(to.at, by)})));
    return points;
}

bool differ(const std::vector<kernel::Vec3> &a, const std::vector<kernel::Vec3> &b) {
    for (std::size_t i = 0; i < a.size(); ++i)
        if (straight(a[i], b[i]).length > SAME)
            return true;
    return false;
}

/** Two pins that a joint may move apart: those of a cable, or of loose wires. */
struct Pair {
    PinPlace from, to;
    std::vector<kernel::Vec3> rest;
    std::vector<std::size_t> by = {}; ///< The movements that move one against the other.
    bool to_moves = true;             ///< Whether the first of them moves the second end in the project.
};

class Planner {
public:
    Planner(const Model &model, PinPlaces &places, const Stop &stop) : m_places(places), m_stand(stances(model)), m_mechanism(model, stop) {}

    CablePlan plan(const Netlist &netlist, const std::vector<std::pair<std::string, std::string>> &wires) {
        CablePlan result;
        std::vector<std::optional<Pair>> pairs;
        std::set<Parts> held;
        for (const auto &cable : netlist.cables) {
            result.cables.push_back({.cable = cable});
            pairs.push_back(pair_of(cable.from, cable.to));
            held.insert(parts_of(cable.from, cable.to));
        }
        for (const auto &[from, to] : wires)
            if (held.insert(parts_of(from, to)).second)
                if (auto pair = pair_of(from, to); pair && m_stand.mover(pair->from) != m_stand.mover(pair->to)) {
                    result.wires.push_back({.from = from, .to = to, .mover = {}, .joint = {}});
                    pairs.push_back(std::move(pair));
                }
        for (std::size_t i = 0; i < result.cables.size(); ++i)
            if (pairs[i])
                stand(result.cables[i]);
        for (std::size_t number = 0; number < m_mechanism.movements().size(); ++number)
            move(number, pairs, result.cables);
        for (std::size_t i = 0; i < pairs.size(); ++i)
            if (pairs[i] && !pairs[i]->by.empty())
                name(*pairs[i], i < result.cables.size() ? &result.cables[i] : nullptr, i < result.cables.size() ? nullptr : &result.wires[i - result.cables.size()]);
        std::erase_if(result.wires, [](const MovingWires &one) { return one.joint.empty(); });
        for (std::size_t i = 0; i < result.cables.size(); ++i)
            if (result.cables[i].cable.way == "chain")
                into_chain(result, result.cables[i], pairs[i]);
        for (auto &chain : result.chains)
            choose(result, chain);
        return result;
    }

private:
    std::optional<Pair> pair_of(const std::string &from, const std::string &to) {
        const auto a = m_places.of(from), b = m_places.of(to);
        return a && b ? std::optional(Pair{.from = *a, .to = *b, .rest = seen(*a, *b, m_stand)}) : std::nullopt;
    }

    void stand(CableReport &report) {
        const auto curve = *curve_at(report.cable, m_places, m_stand);
        report.placed = true;
        report.length = curve.length + 2 * WIRE_END;
        report.radius = curve.radius;
        report.points = curve.points;
        report.model_points = curve_at(report.cable, m_places, Stances{})->points;
        report.poses.push_back({});
    }

    /** Tries one movement from end to end. */
    void move(std::size_t number, std::vector<std::optional<Pair>> &pairs, std::vector<CableReport> &cables) {
        const auto &movement = m_mechanism.movements()[number];
        auto values = movement.values;
        if (movement.open)
            values.insert(values.begin(), movement.now + 1); // to see whom it moves
        std::vector<bool> moved(pairs.size(), false);
        for (std::size_t i = 0; i < values.size(); ++i) {
            const auto there = m_mechanism.at({{number, values[i]}});
            if (!there)
                continue;
            const CablePose pose{.joint = movement.joint, .position = values[i], .turns = movement.turns, .movement = number};
            for (std::size_t one = 0; one < pairs.size(); ++one) {
                if (!pairs[one] || !(moved[one] || differ(pairs[one]->rest, seen(pairs[one]->from, pairs[one]->to, *there))))
                    continue;
                auto &pair = *pairs[one];
                if (!moved[one] && pair.by.empty())
                    pair.to_moves = differ(seen({}, pair.to, m_stand), seen({}, pair.to, *there));
                if (!moved[one])
                    pair.by.push_back(number);
                moved[one] = true;
                if (one < cables.size() && !(movement.open && i == 0))
                    look(cables[one], *there, pose);
            }
        }
        for (std::size_t one = 0; one < cables.size(); ++one)
            if (moved[one])
                note_ends(cables[one], movement, number);
    }

    void look(CableReport &report, const Stances &there, const CablePose &pose) {
        const auto curve = *curve_at(report.cable, m_places, there);
        report.length = std::max(report.length, curve.length + 2 * WIRE_END);
        if (curve.radius < report.radius - SAME) {
            report.radius = curve.radius;
            report.tightest = pose;
        }
    }

    static void note_ends(CableReport &report, const Movement &movement, std::size_t number) {
        if (movement.open)
            report.open_ended.push_back(movement.joint);
        if (movement.values.empty())
            return;
        for (const double value : {movement.values.front(), movement.values.back()})
            report.poses.push_back({.joint = movement.joint, .position = value, .turns = movement.turns, .movement = number});
    }

    void name(const Pair &pair, CableReport *report, MovingWires *wires) const {
        const auto &joint = m_mechanism.movements()[pair.by.front()].joint;
        const auto mover = [&](const std::string &from, const std::string &to) { return std::string(designator_of(pair.to_moves ? to : from)); };
        if (wires) {
            wires->joint = joint;
            wires->mover = mover(wires->from, wires->to);
            return;
        }
        report->joint = joint;
        report->mover = mover(report->cable.from, report->cable.to);
        report->asks = report->cable.way.empty();
    }

    /** Puts a cable into the chain of the slide that moves it; a chain that cannot be says why. */
    void into_chain(CablePlan &plan, const CableReport &report, const std::optional<Pair> &pair) {
        const auto &all = m_mechanism.movements();
        std::vector<std::size_t> slides;
        if (pair)
            std::ranges::copy_if(pair->by, std::back_inserter(slides), [&](std::size_t one) { return !all[one].turns; });
        const auto limited = std::ranges::find_if(slides, [&](std::size_t one) { return all[one].limited; });
        ChainReport chain{.joint = report.joint, .cables = {report.cable.id}, .problem = {}};
        if (!report.placed)
            chain.problem = "An end of " + report.cable.name + " is not in the model, so its chain cannot be worked out.";
        else if (pair->by.empty())
            chain.problem = "No joint moves " + report.cable.name + ", so it needs no cable chain.";
        else if (slides.empty())
            chain.problem = report.joint + " turns. A cable chain is worked out here only for a joint that slides.";
        else if (limited == slides.end())
            chain.problem = all[slides.front()].joint + " slides without limits. Give it both ends of its travel, so that the length of the chain can be worked out.";
        if (!chain.problem.empty()) {
            plan.chains.push_back(std::move(chain));
            return;
        }
        const auto &movement = all[*limited];
        chain.joint = movement.joint;
        chain.travel = std::abs(movement.values.back() - movement.values.front());
        const auto same = std::ranges::find_if(m_chained, [&](const auto &one) { return one.first == *limited; });
        if (same != m_chained.end()) {
            plan.chains[same->second].cables.push_back(report.cable.id);
            return;
        }
        m_chained.emplace_back(*limited, plan.chains.size());
        plan.chains.push_back(std::move(chain));
    }

    /** Chooses the radius by the stiffest cable, and gives each cable its length (C5, C7). */
    void choose(CablePlan &plan, ChainReport &chain) {
        if (!chain.problem.empty())
            return;
        double bend = 0;
        for (const auto &id : chain.cables) {
            const auto &cable = report_of(plan, id)->cable;
            const auto radius = cable.bend ? chain_radius(*cable.bend) : std::nullopt;
            if (!radius) {
                chain.problem = cable.bend ? cable.name + " must not be bent below " + shown(*cable.bend) + " mm, and no cable chain here is that wide."
                                           : "The smallest bend radius of " + cable.name + " is not known, so no cable chain can be chosen.";
                return;
            }
            bend = std::max(bend, *radius);
        }
        chain.chain = chain_for(chain.travel, bend);
        const auto number = std::ranges::find_if(m_chained, [&](const auto &one) { return &plan.chains[one.second] == &chain; })->first;
        for (const auto &id : chain.cables)
            measure(*report_of(plan, id), number, chain.chain.length);
    }

    /** The chain, and the way that is left when the slide is at the middle of its travel, where the chain is fixed. */
    void measure(CableReport &report, std::size_t number, double chain) {
        const auto &values = m_mechanism.movements()[number].values;
        const double middle = (values.front() + values.back()) / 2;
        const auto from = *m_places.of(report.cable.from), to = *m_places.of(report.cable.to);
        double rest = 0;
        const auto take = [&](const std::optional<Stances> &there) {
            if (there)
                rest = std::max(rest, straight(there->of(from), there->of(to)).length);
        };
        take(m_mechanism.at({{number, middle}}));
        for (const auto &pose : report.poses)
            if (pose.movement && *pose.movement != number)
                take(m_mechanism.at({{number, middle}, {*pose.movement, pose.position}}));
        if (rest == 0)
            rest = straight(m_stand.of(from), m_stand.of(to)).length;
        report.length = chain + rest + 2 * WIRE_END;
    }

    static CableReport *report_of(CablePlan &plan, const std::string &id) {
        return &*std::ranges::find_if(plan.cables, [&](const CableReport &one) { return one.cable.id == id; });
    }

    PinPlaces &m_places;
    Stances m_stand;
    Mechanism m_mechanism;
    std::vector<std::pair<std::size_t, std::size_t>> m_chained; ///< By movement, the number of its chain.
};

} // namespace

const ChainReport *CablePlan::chain_of(const std::string &cable) const {
    const auto found = std::ranges::find_if(chains, [&](const ChainReport &one) { return std::ranges::find(one.cables, cable) != one.cables.end(); });
    return found == chains.end() ? nullptr : &*found;
}

std::optional<CableCurve> curve_at(const Cable &cable, PinPlaces &places, const Stances &stand) {
    const auto from = places.of(cable.from), to = places.of(cable.to);
    if (!from || !to)
        return std::nullopt;
    const auto end = [&](const PinPlace &place, const std::string &pin) { return CableEnd{.at = stand.of(place), .out = stand.turned(place.part, places.up(pin))}; };
    std::vector<kernel::Vec3> points;
    for (const auto &at : cable.points)
        points.push_back(stand.of({.part = from->part, .host = {}, .at = at}));
    return cable_curve(end(*from, cable.from), points, end(*to, cable.to), cable.bend.value_or(0));
}

CablePlan cable_plan(const Model &model, PinPlaces &places, const std::vector<std::pair<std::string, std::string>> &pairs, const Stop &stop) {
    const auto stand = stances(model);
    const bool moving = std::ranges::any_of(pairs, [&](const auto &one) {
        const auto from = places.of(one.first), to = places.of(one.second);
        return from && to && stand.mover(*from) != stand.mover(*to);
    });
    if (!model.netlist || (model.netlist->cables.empty() && !moving))
        return {};
    return Planner(model, places, stop).plan(*model.netlist, pairs);
}

const CableReport *cable_with(const CablePlan &plan, const std::string &from, const std::string &to) {
    const CableReport *between = nullptr;
    for (const auto &one : plan.cables) {
        const auto &cable = one.cable;
        if ((cable.from == from && cable.to == to) || (cable.from == to && cable.to == from))
            return &one;
        if (!between && parts_of(cable.from, cable.to) == parts_of(from, to))
            between = &one;
    }
    return between;
}

} // namespace core::electronics
