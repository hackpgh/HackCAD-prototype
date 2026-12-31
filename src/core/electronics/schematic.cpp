#include "core/electronics/schematic.h"

#include "core/electronics/schematic_place.h"
#include "core/electronics/schematic_route.h"
#include "core/electronics/schematic_symbols.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::electronics::schematic {
namespace {

constexpr int ROW = 12 * STEP; ///< What is no further apart in height is read as one row.

/** The name each net is drawn with. Two may be shown alike, as `N3` that was given and the third net without a name; here that would join them. */
std::vector<std::string> names_of(const Netlist &netlist) {
    std::set<std::string> taken;
    for (const auto &net : netlist.nets)
        if (!net.name.empty())
            taken.insert(net.name);
    std::vector<std::string> names;
    for (const auto &net : netlist.nets) {
        auto name = shown_name(net);
        if (net.name.empty()) {
            const auto plain = name;
            for (int count = 2; taken.contains(name); ++count)
                name = plain + " (" + std::to_string(count) + ")";
            taken.insert(name);
        }
        names.push_back(std::move(name));
    }
    return names;
}

class Sheet {
  public:
    Sheet(const Netlist &netlist, const SymbolOf &symbol_of, const std::function<bool()> &stop) : m_netlist(netlist), m_names(names_of(netlist)), m_stop(stop) {
        find_pins();
        for (std::size_t i = 0; i < netlist.nets.size(); ++i) {
            const auto &net = netlist.nets[i];
            const auto &pins = m_wanted.pins[i];
            if (net.role == "supply" || net.role == "ground")
                continue;
            for (const auto &pin : pins)
                m_wanted.net[pin.part][pin.pin] = i;
            if (pins.size() > 1 && pins.size() <= MOST_LINE_PINS && std::ranges::all_of(pins, [](const PinPlace &pin) { return pin.part < MOST_ARRANGED; })) {
                m_line_net.push_back(i);
                m_lines.push_back(pins);
            }
        }
        for (std::size_t part = 0; part < netlist.parts.size(); ++part) {
            std::vector<std::string> names;
            for (const auto net : m_net_of[part]) {
                names.push_back(net == NO_NET ? std::string() : m_names[net]);
                m_wanted.roles[part].push_back(net == NO_NET ? std::string() : netlist.nets[net].role);
            }
            m_wanted.shapes.push_back(shapes_of(netlist.parts[part], symbol_of ? symbol_of(netlist.parts[part]) : std::string(), names));
        }
    }

    Drawing drawn() {
        auto shapes = place(m_wanted, m_stop);
        if (shapes.size() < m_netlist.parts.size())
            return {};
        const std::vector<Shape> arranged(shapes.begin(), shapes.begin() + std::ptrdiff_t(std::min(shapes.size(), MOST_ARRANGED)));
        const auto routes = route(arranged, m_lines, m_stop);
        Drawing result;
        for (std::size_t i = 0; i < shapes.size(); ++i) {
            const auto &part = m_netlist.parts[i];
            auto &shape = shapes[i];
            for (std::size_t pin = 0; pin < shape.pins.size(); ++pin)
                if (const auto net = m_net_of[i][pin]; net != NO_NET)
                    shape.pins[pin].net = m_netlist.nets[net].id;
            result.bounds = i == 0 ? shape.area : around(result.bounds, shape.area);
            result.parts.push_back({part.designator, part.value, part.library, shape.symbol, shape.body, shape.area, std::move(shape.pins), std::move(shape.strokes), std::move(shape.texts)});
        }
        std::vector<const Route *> by_net(m_netlist.nets.size(), nullptr);
        for (std::size_t line = 0; line < routes.size(); ++line)
            if (routes[line])
                by_net[m_line_net[line]] = &*routes[line];
        for (const auto *one : by_net)
            if (one)
                result.bounds = around(result.bounds, box_of(one->lines));
        At loose{result.bounds.left, result.bounds.bottom + 4 * STEP};
        for (std::size_t i = 0; i < m_netlist.nets.size(); ++i)
            result.nets.push_back(net_drawn(i, by_net[i], result, loose));
        for (const auto &net : result.nets)
            for (const auto &label : net.labels)
                result.bounds = around(result.bounds, box_of(label.strokes));
        result.order = order_of(result);
        return result;
    }

  private:
    void find_pins() {
        std::map<std::string, PinPlace, std::less<>> places;
        m_net_of.resize(m_netlist.parts.size());
        for (std::size_t part = 0; part < m_netlist.parts.size(); ++part) {
            const auto &one = m_netlist.parts[part];
            m_net_of[part].assign(one.pins.size(), NO_NET);
            for (std::size_t pin = 0; pin < one.pins.size(); ++pin)
                places.emplace(one.designator + "." + one.pins[pin].number, PinPlace{part, pin});
        }
        m_wanted.net = m_net_of;
        m_wanted.roles.resize(m_netlist.parts.size());
        for (std::size_t net = 0; net < m_netlist.nets.size(); ++net) {
            auto &pins = m_wanted.pins.emplace_back();
            for (const auto &name : m_netlist.nets[net].pins)
                if (const auto found = places.find(name); found != places.end()) {
                    pins.push_back(found->second);
                    m_net_of[found->second.part][found->second.pin] = net;
                }
        }
    }

    DrawnNet net_drawn(std::size_t index, const Route *route, const Drawing &sheet, At &loose) const {
        const auto &net = m_netlist.nets[index];
        DrawnNet result{.id = net.id, .shown = m_names[index], .role = net.role, .by_lines = route != nullptr, .lines = {}, .dots = {}, .labels = {}, .captions = {}};
        const auto pin_of = [&](const PinPlace &one) -> const DrawnPin & { return sheet.parts[one.part].pins[one.pin]; };
        const auto &pins = m_wanted.pins[index];
        if (route) {
            result.lines = route->lines;
            result.dots = route->dots;
            if (!net.name.empty()) {
                const auto level = std::ranges::find_if(pins, [&](const PinPlace &one) { return along(pin_of(one).way).y == 0; });
                result.captions.push_back(caption_at(pin_of(level == pins.end() ? pins.front() : *level), net.name));
            }
            return result;
        }
        for (const auto &one : pins)
            result.labels.push_back(label_at(pin_of(one), m_netlist.parts[one.part].designator, result.shown, net.role));
        if (pins.empty()) {
            auto label = label_at({.number = {}, .name = {}, .at = loose, .way = Way::right, .net = {}}, {}, result.shown, {});
            label.pin.clear();
            label.style = "loose";
            loose.y += 2 * STEP;
            result.labels.push_back(std::move(label));
        }
        return result;
    }

    static std::vector<std::string> order_of(const Drawing &sheet) {
        std::vector<std::size_t> order(sheet.parts.size());
        std::iota(order.begin(), order.end(), std::size_t{0});
        const auto row = [&](std::size_t one) { return ((sheet.parts[one].body.top + sheet.parts[one].body.bottom) / 2 - sheet.bounds.top) / ROW; };
        std::ranges::stable_sort(order, {}, [&](std::size_t one) { return std::pair(row(one), sheet.parts[one].body.left); });
        std::vector<std::string> names;
        for (const auto one : order)
            names.push_back(sheet.parts[one].designator);
        return names;
    }

    const Netlist &m_netlist;
    std::vector<std::string> m_names;                 ///< By net.
    const std::function<bool()> &m_stop;
    std::vector<std::vector<std::size_t>> m_net_of;   ///< By part and pin, the place of its net.
    std::vector<std::vector<PinPlace>> m_lines;       ///< The nets that may be lines, each with its pins,
    std::vector<std::size_t> m_line_net;              ///< and the place of each among all.
    Wanted m_wanted;
};

} // namespace

Drawing draw(const Netlist &netlist, const SymbolOf &symbol_of, const std::function<bool()> &stop) {
    const auto pins = std::accumulate(netlist.parts.begin(), netlist.parts.end(), std::size_t{0}, [](std::size_t sum, const Part &part) { return sum + part.pins.size(); });
    if (pins > MOST_DRAWN_PINS) {
        Drawing none;
        none.problem = "This circuit has more than " + std::to_string(MOST_DRAWN_PINS) + " pins, which HackCAD does not draw as a schematic.";
        return none;
    }
    return Sheet(netlist, symbol_of, stop).drawn();
}

} // namespace core::electronics::schematic
