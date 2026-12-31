#include "core/electronics/stop_rule.h"

#include "core/electronics/pins.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using Nodes = std::set<std::size_t>;

/** A pin with the node it is on: its net, or itself while it is on none. */
struct Lead {
    std::size_t node = 0;
    std::string role, power;
    bool io = false; ///< A program can use it.

    bool feeds() const { return role == "supply" || role == "power"; }
};

struct Member {
    const Part *part = nullptr;
    std::vector<Lead> leads = {};
    bool stop = false, controller = false, relay = false;
    bool told = false; ///< The library says of its pins what they do with the current of a motor.

    bool motor() const { return part->prefix == "M"; }
    /** A part of which nothing is said but that it has two ends, such as a resistor or a switch. */
    bool two_ends() const { return !told && !controller && !motor() && part->prefix != "J" && leads.size() == 2; }
    std::vector<std::size_t> nodes(std::string_view power) const {
        std::vector<std::size_t> found;
        for (const auto &lead : leads)
            if (lead.power == power)
                found.push_back(lead.node);
        return found;
    }
};

/** What lets current through at one time. */
struct State {
    const Member *open = nullptr;      ///< The emergency stop that is pressed.
    std::set<const Member *> broken = {};  ///< The relays whose coil has no current.
    const Member *beside = nullptr;    ///< The relay whose coil is looked at: a part from one end of it to the other is left out.
};

class Wiring {
  public:
    explicit Wiring(const Model &model) : book_(model), nets_(book_.netlist().nets) {
        std::map<std::string, std::size_t, std::less<>> node_of;
        for (std::size_t i = 0; i < nets_.size(); ++i)
            for (const auto &pin : nets_[i].pins)
                node_of.emplace(pin, i);
        count_ = nets_.size();
        for (const auto &part : book_.netlist().parts)
            members_.push_back(member(part, node_of));
        find_grounds();
        find_sources();
        const State closed;
        reached_ = supplied(closed);
        for (const auto &one : members_)
            if (one.relay && coil_flows(one, closed))
                live_.insert(&one);
    }

    std::vector<StopFinding> findings() const {
        std::vector<StopFinding> found;
        const auto stops = std::ranges::count_if(members_, &Member::stop);
        std::vector<const Member *> fed;
        std::vector<std::string> without, all;
        for (const auto &one : members_) {
            if (!target(one))
                continue;
            const bool has = reaches(one, reached_);
            if (has)
                fed.push_back(&one);
            else
                without.push_back(one.part->designator);
            all.push_back(one.part->designator);
        }
        for (const auto &one : members_)
            if (one.stop)
                judge(one, fed, found);
        if (stops == 0 && !all.empty())
            found.push_back({.kind = StopFinding::Kind::missing, .motors = all});
        if (stops > 0 && !without.empty())
            found.push_back({.kind = StopFinding::Kind::unsupplied, .motors = without});
        return found;
    }

  private:
    Member member(const Part &part, const std::map<std::string, std::size_t, std::less<>> &node_of) {
        Member one{.part = &part, .controller = book_.is_controller(part)};
        const auto known = book_.library(part);
        one.stop = known && known->electronic->has_rule(library::BREAKS_MOTOR_POWER);
        for (const auto &pin : part.pins) {
            const auto name = part.designator + "." + pin.number;
            const auto facts = book_.facts(name);
            const auto on = node_of.find(name);
            one.leads.push_back({.node = on == node_of.end() ? count_++ : on->second, .role = pin.role, .power = facts.power, .io = !facts.can.empty()});
            one.told = one.told || !facts.power.empty();
        }
        one.relay = !one.nodes("common").empty() && one.nodes("coil").size() == 2;
        return one;
    }

    /** Calls `join(from, to)` for every way the current can take through a part. */
    template <class Join> void through(const Member &one, const State &state, Join join) const {
        const auto both = [&](const std::vector<std::size_t> &nodes) {
            for (std::size_t i = 1; i < nodes.size(); ++i) {
                join(nodes[0], nodes[i]);
                join(nodes[i], nodes[0]);
            }
        };
        const auto of = [&](auto wanted) {
            std::vector<std::size_t> nodes;
            for (const auto &lead : one.leads)
                if (wanted(lead))
                    nodes.push_back(lead.node);
            return nodes;
        };
        if (one.stop) {
            if (&one != state.open)
                both(one.nodes("contact"));
            return;
        }
        if (!one.nodes("common").empty()) { // the closed contact counts always, the open one until the coil is known to be without current
            both(of([&](const Lead &lead) { return lead.power == "common" || lead.power == "closed" || (lead.power == "open" && !state.broken.contains(&one)); }));
            return;
        }
        if (one.told) {
            both(one.nodes("motor"));
            for (const auto from : one.nodes("motor"))
                for (const auto to : one.nodes("switched"))
                    join(from, to);
        }
        if (one.controller) {
            both(of([](const Lead &lead) { return lead.feeds(); }));
        } else if (one.motor() || (!one.told && one.part->prefix != "J")) {
            if (state.beside && one.two_ends() && parallel(one, *state.beside))
                return;
            both(of([](const Lead &lead) { return lead.role != "ground"; }));
        }
    }

    static bool parallel(const Member &one, const Member &relay) {
        const auto coil = relay.nodes("coil");
        const auto a = one.leads[0].node, b = one.leads[1].node;
        return (a == coil[0] && b == coil[1]) || (a == coil[1] && b == coil[0]);
    }

    /** All nodes that the current reaches from `from`, without those of `barred`. */
    Nodes spread(const Nodes &from, const State &state, const Nodes &barred) const {
        std::vector<std::vector<std::size_t>> ways(count_);
        for (const auto &one : members_)
            through(one, state, [&](std::size_t a, std::size_t b) { ways[a].push_back(b); });
        return walk(from, ways, barred);
    }
    static Nodes walk(const Nodes &from, const std::vector<std::vector<std::size_t>> &ways, const Nodes &barred) {
        Nodes seen;
        std::vector<std::size_t> open;
        const auto visit = [&](std::size_t node) {
            if (!barred.contains(node) && seen.insert(node).second)
                open.push_back(node);
        };
        std::ranges::for_each(from, visit);
        while (!open.empty()) {
            const auto node = open.back();
            open.pop_back();
            std::ranges::for_each(ways[node], visit);
        }
        return seen;
    }

    void find_grounds() {
        for (const auto &one : members_)
            for (const auto &lead : one.leads) {
                if (lead.power == "source")
                    given_.insert(lead.node);
                if (lead.role == "ground" || (lead.node < nets_.size() && nets_[lead.node].role == "ground"))
                    grounds_.insert(lead.node);
            }
        for (const auto node : given_)
            grounds_.erase(node);
        const auto closed = returning({});
        for (const auto node : grounds_)
            if (!closed.contains(node))
                loose_grounds_.insert(node);
    }

    /** The nodes from which the current finds its way back to a supply or a controller. */
    Nodes returning(const State &state) const {
        Nodes from = loose_grounds_;
        std::vector<std::vector<std::size_t>> ways(count_);
        for (const auto &one : members_) {
            const bool gives = one.controller || one.part->prefix == "BT" || one.part->prefix == "PS" || one.part->prefix == "J" || !one.nodes("source").empty();
            std::optional<std::size_t> first;
            for (const auto &lead : one.leads) {
                if (lead.role != "ground")
                    continue;
                if (gives)
                    from.insert(lead.node);
                // The grounds of a part are one piece of copper, but the end of a coil is no way for another part.
                if (first && !one.relay) {
                    ways[*first].push_back(lead.node);
                    ways[lead.node].push_back(*first);
                }
                first = first.value_or(lead.node);
            }
            if (one.stop || one.relay || one.two_ends())
                through(one, state, [&](std::size_t a, std::size_t b) { ways[a].push_back(b); });
        }
        return walk(from, ways, given_);
    }

    /** The supplies: what is said to be one, then what is likely one and gets its current from no other. */
    void find_sources() {
        sources_ = given_;
        for (const auto &one : members_)
            if (one.part->prefix == "BT" && !one.told)
                add_feeds(one, true);
        for (const auto *prefix : {"J", "PS"})
            for (const auto &one : members_)
                if (one.part->prefix == prefix && !one.told)
                    add_feeds(one, false);
        for (const auto &one : members_)
            if (one.controller)
                add_feeds(one, false);
        for (std::size_t i = 0; i < nets_.size(); ++i) // a net that a member named, such as 12V, whose supply is not drawn
            if (nets_[i].role == "supply" && !nets_[i].name.empty())
                add_source(i, false);
    }
    void add_feeds(const Member &one, bool surely) {
        for (const auto &lead : one.leads)
            if (lead.feeds() || (!one.controller && lead.node < nets_.size() && nets_[lead.node].role == "supply"))
                add_source(lead.node, surely);
    }
    void add_source(std::size_t node, bool surely) {
        if (surely || !supplied({}).contains(node))
            sources_.insert(node);
    }

    Nodes supplied(const State &state) const { return spread(sources_, state, grounds_); }

    /** Whether the coil of a relay can have current: one end gets it and the other lets it go on. */
    bool coil_flows(const Member &relay, State state) const {
        state.beside = &relay;
        auto from = sources_;
        Nodes pins;
        for (const auto &one : members_)
            for (const auto &lead : one.leads)
                if (one.controller && lead.io)
                    pins.insert(lead.node);
        from.insert(pins.begin(), pins.end());
        const auto fed = spread(from, state, grounds_);
        auto back = returning(state);
        back.insert(pins.begin(), pins.end());
        const auto coil = relay.nodes("coil");
        const auto flows = [&](std::size_t in, std::size_t out) { return fed.contains(in) && back.contains(out); };
        return flows(coil[0], coil[1]) || flows(coil[1], coil[0]);
    }

    /** What lets current through after an emergency stop was pressed and the relays have fallen back. */
    State pressed(const Member &stop) const {
        State state{.open = &stop};
        for (bool changed = true; changed;) {
            changed = false;
            for (const auto *relay : live_)
                if (!state.broken.contains(relay) && !coil_flows(*relay, state)) {
                    state.broken.insert(relay);
                    changed = true;
                }
        }
        return state;
    }

    /** A motor, or a driver of motors while none is wired to it. */
    bool target(const Member &one) const {
        if (one.motor())
            return true;
        const auto outputs = one.nodes("switched");
        return !one.nodes("motor").empty() && std::ranges::none_of(members_, [&](const Member &other) {
            return other.motor() && std::ranges::any_of(other.leads, [&](const Lead &lead) { return std::ranges::find(outputs, lead.node) != outputs.end(); });
        });
    }
    static bool reaches(const Member &one, const Nodes &nodes) {
        return std::ranges::any_of(one.leads, [&](const Lead &lead) { return (one.motor() || lead.power == "motor") && nodes.contains(lead.node); });
    }

    /** The controller that is told by a contact, directly or through parts with two ends. */
    std::string controller_at(const Member &stop) const {
        std::vector<std::vector<std::size_t>> ways(count_);
        for (const auto &one : members_)
            if (one.two_ends())
                through(one, {}, [&](std::size_t a, std::size_t b) { ways[a].push_back(b); });
        const auto contacts = stop.nodes("contact");
        const auto touched = walk({contacts.begin(), contacts.end()}, ways, grounds_);
        for (const auto &one : members_)
            if (one.controller && std::ranges::any_of(one.leads, [&](const Lead &lead) { return !lead.feeds() && lead.role != "ground" && touched.contains(lead.node); }))
                return one.part->designator;
        return {};
    }

    bool connected(const Member &stop) const {
        return std::ranges::count_if(stop.leads, [&](const Lead &lead) {
                   return lead.power == "contact" && lead.node < nets_.size() &&
                          std::ranges::any_of(nets_[lead.node].pins, [&](const std::string &pin) { return designator_of(pin) != stop.part->designator; });
               }) >= 2;
    }

    void judge(const Member &stop, const std::vector<const Member *> &fed, std::vector<StopFinding> &found) const {
        using Kind = StopFinding::Kind;
        const auto &name = stop.part->designator;
        if (!connected(stop)) {
            found.push_back({.kind = Kind::loose, .stop = name});
            return;
        }
        const auto state = pressed(stop);
        const auto left = supplied(state);
        std::vector<const Member *> cut, kept;
        for (const auto *one : fed)
            (reaches(*one, left) ? kept : cut).push_back(one);
        if (cut.empty())
            if (const auto controller = controller_at(stop); !controller.empty()) {
                found.push_back({.kind = Kind::only_tells, .stop = name, .controller = controller});
                return;
            }
        for (const auto *one : kept)
            found.push_back({.kind = Kind::bypassed, .stop = name, .motors = {one->part->designator}});
        if (!kept.empty())
            return;
        StopFinding good{.kind = cut.empty() ? Kind::nothing : Kind::breaks, .stop = name};
        for (const auto *one : cut)
            good.motors.push_back(one->part->designator);
        if (!cut.empty())
            good.relay = relay_for(*cut.front(), state);
        found.push_back(std::move(good));
    }

    /** The relay without which a motor would keep its power; empty when the contact breaks it by itself. */
    std::string relay_for(const Member &motor, const State &state) const {
        for (const auto &one : members_) {
            if (!state.broken.contains(&one))
                continue;
            auto without = state;
            without.broken.erase(&one);
            if (reaches(motor, supplied(without)))
                return one.part->designator;
        }
        if (reaches(motor, supplied({.open = state.open}))) // several break it together
            for (const auto &one : members_)
                if (state.broken.contains(&one))
                    return one.part->designator;
        return {};
    }

    PinBook book_;
    const std::vector<Net> &nets_;
    std::size_t count_ = 0;
    std::vector<Member> members_;
    Nodes given_;         // what the library says is a supply
    Nodes sources_;
    Nodes grounds_;       // no current for a motor goes on from here
    Nodes loose_grounds_; // of them, those that lead to no supply that is known: they count as ground all the same
    Nodes reached_;       // from the supplies, while nothing is pressed
    std::set<const Member *> live_; // the relays whose coil has current then
};

} // namespace

std::vector<StopFinding> check_stops(const Model &model) {
    if (!model.netlist)
        return {};
    return Wiring(model).findings();
}

} // namespace core::electronics
