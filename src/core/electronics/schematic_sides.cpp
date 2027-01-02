#include "core/electronics/schematic_sides.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace core::electronics::schematic {
namespace {

constexpr std::array<std::string_view, 4> DRIVERS = {"button", "switch", "potentiometer", "photoresistor"};
constexpr std::array<std::string_view, 2> DRIVEN = {"led", "motor"};
constexpr std::array<std::string_view, 10> BUS_NAMES = {"SDA", "SCL", "TX", "RX", "TXD", "RXD", "MISO", "MOSI", "SCK", "CS"};
constexpr std::size_t ROUND_FROM = 8; ///< From this many pins a box counts round, as an integrated circuit; one with fewer goes from top to bottom twice.

template <typename List> bool has(const List &list, std::string_view word) { return std::ranges::find(list, word) != list.end(); }

/** The number in a name, as 13 in `D13`; none counts last. */
int number_in(std::string_view name) {
    int number = -1;
    for (const char letter : name)
        if (letter >= '0' && letter <= '9' && number < 100000)
            number = std::max(number, 0) * 10 + (letter - '0');
    return number < 0 ? 1000000 : number;
}

class Sorter {
  public:
    explicit Sorter(const Circuit &circuit) : m_circuit(circuit) {}

    Sides all() {
        const auto count = m_circuit.netlist->parts.size();
        m_sides.side.assign(count, 0);
        for (std::size_t part = 0; part < count && m_sides.controller == NO_PART; ++part)
            if (is_controller(part))
                m_sides.controller = part;
        if (m_sides.controller != NO_PART)
            find_sides();
        for (std::size_t part = 0; part < count; ++part)
            m_sides.boxes.push_back(is_controller(part) ? controller_box(part) : plain_box(part));
        return std::move(m_sides);
    }

  private:
    [[nodiscard]] const std::vector<Pin> &pins_of(std::size_t part) const { return m_circuit.netlist->parts[part].pins; }
    [[nodiscard]] bool is_controller(std::size_t part) const { return m_circuit.looks[part] && m_circuit.looks[part]->is_controller(); }
    [[nodiscard]] const library::PinFacts *facts_at(const PinPlace &at) const {
        const auto &looks = m_circuit.looks[at.part];
        return looks ? looks->facts_of(pins_of(at.part)[at.pin].number) : nullptr;
    }
    [[nodiscard]] std::string_view role_of(std::size_t net) const { return net == NO_NET ? std::string_view() : std::string_view(m_circuit.netlist->nets[net].role); }
    [[nodiscard]] bool is_signal(std::size_t net) const { return net != NO_NET && role_of(net) != "supply" && role_of(net) != "ground"; }

    /** -1 for a part that tells the controller something, 1 for one that does what it says, 0 when its library part does not say. */
    [[nodiscard]] int drive_of(std::size_t part) const {
        const auto &looks = m_circuit.looks[part];
        if (!looks)
            return 0;
        if (has(DRIVERS, looks->symbol))
            return -1;
        if (has(DRIVEN, looks->symbol))
            return 1;
        int sum = 0;
        for (const auto &fact : looks->facts)
            sum += fact.needs == "in" || fact.needs == "analog" || fact.needs == "interrupt" ? -1 : fact.needs == "out" || fact.needs == "pwm" ? 1 : 0;
        return sum < 0 ? -1 : sum > 0 ? 1 : 0;
    }

    /** Spreads the sides of `from` over the signal nets to the parts that have none, the nearest first. */
    void spread(std::vector<std::size_t> from) {
        for (std::size_t i = 0; i < from.size(); ++i)
            for (const auto net : m_circuit.net_of[from[i]]) {
                if (!is_signal(net) || m_seen[net])
                    continue;
                m_seen[net] = true;
                for (const auto &pin : m_circuit.pins[net])
                    if (pin.part != m_sides.controller && m_sides.side[pin.part] == 0) {
                        m_sides.side[pin.part] = m_sides.side[from[i]];
                        from.push_back(pin.part);
                    }
            }
    }

    void find_sides() {
        m_seen.assign(m_circuit.pins.size(), false);
        std::vector<std::size_t> known;
        for (const int side : {-1, 1})
            for (std::size_t part = 0; part < m_sides.side.size(); ++part)
                if (part != m_sides.controller && drive_of(part) == side) {
                    m_sides.side[part] = side;
                    known.push_back(part);
                }
        spread(known);
        // What is left says nothing of itself: the pin of the controller that it is on does.
        known.clear();
        const auto &nets = m_circuit.net_of[m_sides.controller];
        for (std::size_t pin = 0; pin < nets.size(); ++pin)
            if (is_signal(nets[pin]))
                for (const auto &other : m_circuit.pins[nets[pin]])
                    if (other.part != m_sides.controller && m_sides.side[other.part] == 0) {
                        m_sides.side[other.part] = listens({m_sides.controller, pin}) ? -1 : 1;
                        known.push_back(other.part);
                    }
        spread(known);
        // And what has no signal at all gives the current, or takes none: a battery, a plug.
        for (std::size_t part = 0; part < m_sides.side.size(); ++part)
            if (part != m_sides.controller && m_sides.side[part] == 0 && std::ranges::any_of(m_circuit.net_of[part], [&](std::size_t net) { return role_of(net) == "supply"; }) &&
                std::ranges::none_of(m_circuit.net_of[part], [&](std::size_t net) { return is_signal(net); }))
                m_sides.side[part] = -1;
    }

    [[nodiscard]] bool listens(const PinPlace &at) const {
        const auto *facts = facts_at(at);
        return group_of(at) == "analog" || (facts && facts->input_only());
    }

    /** Whether another part on the net of a pin wants one of some abilities. */
    template <typename Wants> [[nodiscard]] bool is_asked(const PinPlace &at, Wants wants) const {
        const auto net = m_circuit.net_of[at.part][at.pin];
        return net != NO_NET && std::ranges::any_of(m_circuit.pins[net], [&](const PinPlace &other) {
                   const auto *facts = other.part == at.part ? nullptr : facts_at(other);
                   return facts && wants(other.part, facts->needs);
               });
    }

    [[nodiscard]] std::string group_of(const PinPlace &at) const {
        const auto &pin = pins_of(at.part)[at.pin];
        const auto *facts = facts_at(at);
        if (pin.role == "supply" || pin.role == "power")
            return "power";
        if (pin.role == "ground")
            return "ground";
        const auto &looks = *m_circuit.looks[at.part];
        const auto does_bus = [](const library::PinFacts &one) { return one.can_do("sda") || one.can_do("scl"); };
        if (facts && does_bus(*facts) &&
            (std::ranges::count_if(looks.facts, does_bus) <= 2 || is_asked(at, [](std::size_t, const std::string &needs) { return needs == "sda" || needs == "scl"; })))
            return "bus";
        if (has(BUS_NAMES, pin.name))
            return "bus";
        if (!facts || facts->can.empty())
            return "other";
        const auto measures = [&](std::size_t part, const std::string &needs) {
            return needs == "analog" || m_circuit.looks[part]->symbol == "photoresistor" || m_circuit.looks[part]->symbol == "potentiometer";
        };
        if (pin.role == "analog" || (facts->can_do("analog") && (!facts->can_do("out") || is_asked(at, measures))))
            return "analog";
        return "digital";
    }

    static int rank(std::string_view group) { return group == "analog" ? 0 : group == "digital" ? 1 : group == "bus" ? 2 : 3; }

    BoxSides controller_box(std::size_t part) const {
        BoxSides box;
        const auto &pins = pins_of(part);
        const auto &nets = m_circuit.net_of[part];
        std::vector<std::size_t> free;
        for (std::size_t pin = 0; pin < pins.size(); ++pin) {
            const auto group = box.groups.emplace_back(group_of({part, pin}));
            if (group == "power" || group == "ground") {
                (group == "power" ? box.top : box.bottom).push_back(pin);
                continue;
            }
            int side = 0;
            if (is_signal(nets[pin]))
                for (const auto &other : m_circuit.pins[nets[pin]])
                    side += other.part == part ? 0 : m_sides.side[other.part];
            if (side == 0 && group == "digital")
                free.push_back(pin);
            else
                (side < 0 || (side == 0 && group == "analog") ? box.left : box.right).push_back(pin);
        }
        // The digital pins that nothing says a side of make both sides about as high.
        const auto by_number = [&](std::size_t pin) { return std::tuple(rank(box.groups[pin]), number_in(pins[pin].name.empty() ? pins[pin].number : pins[pin].name), pin); };
        std::ranges::sort(free, {}, by_number);
        const auto all = free.size() + box.left.size() + box.right.size();
        const auto to_left = std::min(free.size(), all / 2 > box.left.size() ? all / 2 - box.left.size() : 0);
        const auto split = free.begin() + std::ptrdiff_t(free.size() - to_left);
        box.right.insert(box.right.end(), free.begin(), split);
        box.left.insert(box.left.end(), split, free.end());
        std::ranges::sort(box.left, {}, by_number);
        std::ranges::sort(box.right, {}, by_number);
        return box;
    }

    /** Supply on top, ground below, and what belongs to the controller on the side of it. */
    BoxSides plain_box(std::size_t part) const {
        BoxSides box;
        const auto &pins = pins_of(part);
        const auto &nets = m_circuit.net_of[part];
        std::vector<std::size_t> facing, rest;
        for (std::size_t pin = 0; pin < pins.size(); ++pin) {
            const auto net = role_of(nets[pin]);
            const auto role = net == "supply" || net == "ground" ? net : std::string_view(pins[pin].role);
            if (role == "supply" || role == "power")
                box.top.push_back(pin);
            else if (role == "ground")
                box.bottom.push_back(pin);
            else
                (faces(part, pin) ? facing : rest).push_back(pin);
        }
        if (!facing.empty() && !rest.empty()) {
            const bool is_left = m_sides.side[part] < 0;
            box.left = is_left ? rest : facing;
            box.right = is_left ? facing : rest;
            return box;
        }
        const auto &both = facing.empty() ? rest : facing;
        const auto half = std::ptrdiff_t((both.size() + 1) / 2);
        box.left.assign(both.begin(), both.begin() + half);
        box.right.assign(both.begin() + half, both.end());
        if (pins.size() >= ROUND_FROM)
            std::ranges::reverse(box.right);
        return box;
    }

    [[nodiscard]] bool faces(std::size_t part, std::size_t pin) const {
        if (m_sides.side[part] == 0)
            return false;
        const auto *facts = facts_at({part, pin});
        const auto net = m_circuit.net_of[part][pin];
        return (facts && !facts->needs.empty()) || (is_signal(net) && std::ranges::any_of(m_circuit.pins[net], [&](const PinPlace &other) { return other.part == m_sides.controller; }));
    }

    const Circuit &m_circuit;
    Sides m_sides;
    std::vector<bool> m_seen; ///< The nets that spread() was on.
};

} // namespace

Sides sides_of(const Circuit &circuit) { return Sorter(circuit).all(); }

std::vector<std::size_t> outward(const Circuit &circuit, std::size_t controller) {
    std::vector<std::size_t> order;
    std::vector<bool> there(circuit.net_of.size(), false), seen(circuit.pins.size(), false);
    const auto from = [&](std::size_t first) {
        if (first >= there.size() || there[first])
            return;
        there[first] = true;
        order.push_back(first);
        for (std::size_t i = order.size() - 1; i < order.size(); ++i)
            for (const auto net : circuit.net_of[order[i]]) {
                if (net == NO_NET || seen[net] || circuit.netlist->nets[net].role == "supply" || circuit.netlist->nets[net].role == "ground")
                    continue;
                seen[net] = true;
                for (const auto &pin : circuit.pins[net])
                    if (!there[pin.part]) {
                        there[pin.part] = true;
                        order.push_back(pin.part);
                    }
            }
    };
    from(controller);
    for (std::size_t part = 0; part < there.size(); ++part)
        from(part);
    return order;
}

} // namespace core::electronics::schematic
