/**
 * @file
 * From the nets of the circuit to the wires that somebody has to cut.
 */
#include "core/electronics/wire_list.h"

#include "core/bodies.h"
#include "core/csv.h"
#include "core/electronics/links.h"
#include "core/electronics/remembered.h"
#include "core/electronics/wire_length.h"
#include "core/electronics/wire_travel.h"
#include "core/electronics/wiring.h"
#include "core/stock/library.h"
#include "core/units.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using Stop = std::function<bool()>;

/** How finely a round face is taken for a wire that lies on it: mm, and degrees. */
constexpr double CHORD = 0.1, FACET = 15;
/** How far apart two pins are when one has no place: more than any model. */
constexpr double NOWHERE = 1e12;
constexpr std::size_t LISTS = 8, GROUNDS = 8;

/** The pins of a net that are joined without a loose wire: those of one part, and of parts on one board. */
struct NetPins {
    std::vector<std::string> pins, layouts; ///< The layout of each pin; empty for none.
    Sets sets;

    NetPins(const Net &net, const PinPlaces &places) : pins(net.pins), sets(net.pins.size()) {
        std::map<std::string, std::size_t, std::less<>> first;
        for (std::size_t i = 0; i < pins.size(); ++i) {
            const std::string part(designator_of(pins[i]));
            layouts.push_back(places.layout_of(part));
            const auto group = layouts.back().empty() ? "part " + part : "board " + layouts.back();
            if (const auto [known, fresh] = first.try_emplace(group, i); !fresh)
                sets.join(i, known->second);
        }
    }

    std::optional<std::size_t> of(const std::string &pin) const {
        const auto found = std::ranges::find(pins, pin);
        return found == pins.end() ? std::nullopt : std::optional(static_cast<std::size_t>(found - pins.begin()));
    }
};

/** The wires that no member drew: the shortest that join what is still apart. */
void add_shortest(NetPins &all, PinPlaces &places, const Stances &stand, std::vector<WireRow> &rows, const WireRow &pattern) {
    std::vector<std::size_t> there, sets;
    std::vector<std::optional<kernel::Vec3>> at;
    for (std::size_t i = 0; i < all.pins.size(); ++i) {
        const auto place = places.of(all.pins[i]);
        if (!place && all.layouts[i].empty())
            continue; // only in the circuit so far
        there.push_back(i);
        sets.push_back(all.sets.of(i));
        at.push_back(place ? std::optional(stand.of(*place)) : std::nullopt);
    }
    const auto apart = [&](std::size_t a, std::size_t b) { return at[a] && at[b] ? straight(*at[a], *at[b]).length : NOWHERE; };
    for (const auto &[from, to] : shortest_links(sets, apart)) {
        auto row = pattern;
        row.from = all.pins[there[from]];
        row.to = all.pins[there[to]];
        rows.push_back(std::move(row));
    }
}

/** The wires that run in a cable take its length and its way. */
void run_in_cables(WireList &list) {
    for (auto &row : list.rows) {
        const auto *cable = cable_with(list.cables, row.from, row.to);
        if (!cable || !cable->placed)
            continue;
        const auto *chain = list.cables.chain_of(cable->cable.id);
        const bool chained = chain && chain->problem.empty();
        row.length = cable->length;
        row.how = chained ? "chain" : "cable";
        row.open_ended = cable->open_ended;
        row.points = cable->points;
        row.model_points = cable->model_points;
    }
}

/** What a list depends on; two models with the same have the same list. */
using Key = std::vector<std::shared_ptr<const void>>;

Key key_of(const Model &model) {
    Key key{model.netlist};
    const auto add = [&](const auto &list) {
        key.push_back(nullptr);
        key.insert(key.end(), list.begin(), list.end());
    };
    add(model.layouts);
    add(model.parts);
    add(model.parameters);
    add(model.instances);
    add(model.assemblies);
    add(model.mates);
    add(model.placings);
    add(model.links);
    for (const auto &[id, text] : model.library)
        key.push_back(text);
    return key;
}

/** The faces of a body, for the wires on it; null when it has none. */
std::shared_ptr<const WireGround> ground_of(const Model &model, const std::string &body) {
    static Remembered<std::shared_ptr<const void>, WireGround> known(GROUNDS);
    const auto made = solid(model, body);
    if (!made || !*made)
        return nullptr;
    const auto solid = **made;
    if (auto found = known.find(solid))
        return found;
    std::shared_ptr<const WireGround> ground;
    if (solid->mesh)
        ground = std::make_shared<const WireGround>(*solid->mesh);
    else if (const auto mesh = kernel::tessellate(solid->shape, CHORD, FACET))
        ground = std::make_shared<const WireGround>(*mesh);
    if (ground)
        known.keep(solid, ground);
    return ground;
}

/** Fills in the lengths of rows from where their pins are. */
class Lengths {
public:
    Lengths(const Model &model, PinPlaces &places, const Stop &stop) : m_model(model), m_places(places), m_stop(stop), m_stand(stances(model)) {}

    void fill(std::vector<WireRow> &rows) {
        std::map<std::string, std::vector<std::size_t>, std::less<>> along; // by pin, the rows that begin there and lie on a body
        std::vector<Travel> travels;
        std::vector<std::size_t> travelling;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            auto &row = rows[i];
            const auto from = m_places.of(row.from), to = m_places.of(row.to);
            if (!from || !to)
                continue;
            set(row, straight(m_stand.of(*from), m_stand.of(*to)), "straight");
            row.model_points = {from->at, to->at};
            if (!from->host.empty() && from->host == to->host && from->part == to->part)
                along[row.from].push_back(i);
            else if (m_stand.mover(*from) != m_stand.mover(*to)) {
                travels.push_back({.from = *from, .to = *to});
                travelling.push_back(i);
            }
        }
        for (const auto &[pin, on] : along)
            follow_faces(rows, pin, on);
        reckon(m_model, m_stand, travels, m_stop);
        for (std::size_t i = 0; i < travels.size(); ++i)
            if (travels[i].moves) {
                auto &row = rows[travelling[i]];
                row.length = travels[i].longest + 2 * WIRE_END;
                row.how = "travel";
                row.open_ended = travels[i].open_ended;
            }
    }

private:
    static void set(WireRow &row, WirePath path, const char *how) {
        row.length = path.length + 2 * WIRE_END;
        row.points = std::move(path.points);
        row.how = how;
    }

    void follow_faces(std::vector<WireRow> &rows, const std::string &pin, const std::vector<std::size_t> &on) {
        if (m_stop && m_stop())
            return;
        const auto from = *m_places.of(pin);
        const auto ground = ground_of(m_model, from.host);
        if (!ground)
            return;
        std::vector<kernel::Vec3> to;
        for (const auto row : on)
            to.push_back(m_places.of(rows[row].to)->at);
        auto paths = ground->paths(from.at, to);
        for (std::size_t i = 0; i < on.size(); ++i) {
            rows[on[i]].model_points = paths[i].points;
            for (auto &point : paths[i].points)
                point = m_stand.of({.part = from.part, .host = {}, .at = point});
            set(rows[on[i]], std::move(paths[i]), "faces");
        }
    }

    const Model &m_model;
    PinPlaces &m_places;
    const Stop &m_stop;
    Stances m_stand;
};

bool gives(const Netlist &netlist, const std::string &pin) {
    const auto *part = part_named(netlist, designator_of(pin));
    const auto found = part ? std::ranges::find(part->pins, number_of_pin(pin), &Pin::number) : std::vector<Pin>::const_iterator{};
    return part && found != part->pins.end() && (found->role == "supply" || found->role == "power");
}

} // namespace

double with_spare(double length) { return std::ceil((length * WIRE_SPARE - 1e-6) / 10) * 10; }

std::vector<WireRow> loose_wires(const Model &model, PinPlaces &places) {
    std::vector<WireRow> rows;
    if (!model.netlist)
        return rows;
    const auto stand = stances(model);
    std::map<std::string, std::vector<const LooseWire *>, std::less<>> drawn; // by net
    for (const auto &wire : model.netlist->wires)
        if (const auto *net = net_of(*model.netlist, wire.from); net && net == net_of(*model.netlist, wire.to))
            drawn[net->id].push_back(&wire);
    for (const auto &net : model.netlist->nets) {
        if (net.pins.size() < 2)
            continue;
        NetPins all(net, places);
        const WireRow pattern{.from = {}, .to = {}, .net = net.id, .colour = wire_colour(&net), .length = {}, .how = {}, .open_ended = {}, .points = {}, .model_points = {}};
        for (const auto *wire : drawn[net.id]) {
            const auto from = *all.of(wire->from), to = *all.of(wire->to);
            if (!all.layouts[from].empty() && all.layouts[from] == all.layouts[to])
                continue; // the board makes it now
            all.sets.join(from, to);
            auto row = pattern;
            row.from = wire->from;
            row.to = wire->to;
            row.drawn = true;
            row.typed = wire->length.has_value();
            row.length = wire->length;
            rows.push_back(std::move(row));
        }
        add_shortest(all, places, stand, rows, pattern);
    }
    return rows;
}

std::shared_ptr<const WireList> wire_list(const Model &model, const Stop &stop) {
    static Remembered<Key, WireList> known(LISTS);
    auto key = key_of(model);
    if (auto found = known.find(key))
        return found;
    auto whole = model;
    adopt_parts(whole);
    PinPlaces places(whole);
    auto list = std::make_shared<WireList>();
    list->rows = loose_wires(whole, places);
    std::vector<std::optional<double>> typed;
    for (const auto &row : list->rows)
        typed.push_back(row.length);
    Lengths(whole, places, stop).fill(list->rows);
    std::vector<std::pair<std::string, std::string>> pairs;
    for (const auto &row : list->rows)
        pairs.emplace_back(row.from, row.to);
    list->cables = cable_plan(whole, places, pairs, stop);
    run_in_cables(*list);
    for (std::size_t i = 0; i < typed.size(); ++i) {
        auto &row = list->rows[i];
        if (typed[i]) {
            row.length = typed[i];
            row.how = "typed";
        }
        list->length += row.length.value_or(0);
        list->spare += row.spare().value_or(0);
        list->unknown += row.length ? 0 : 1;
    }
    if (!stop || !stop()) // else it may lack something
        known.keep(std::move(key), list);
    return list;
}

std::vector<std::string> beyond(const Model &model, const std::vector<WireRow> &rows, std::size_t row) {
    const auto &gone = rows[row];
    const auto *net = net_with(*model.netlist, gone.net);
    if (!net)
        return {};
    NetPins all(*net, PinPlaces(model));
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (i != row && rows[i].net == gone.net)
            all.sets.join(*all.of(rows[i].from), *all.of(rows[i].to));
    const auto from = all.sets.of(*all.of(gone.from)), to = all.sets.of(*all.of(gone.to));
    if (from == to)
        return {}; // another way still joins them
    const auto side = [&](std::size_t set) {
        std::vector<std::string> pins;
        for (std::size_t i = 0; i < all.pins.size(); ++i)
            if (all.sets.of(i) == set)
                pins.push_back(all.pins[i]);
        return pins;
    };
    const auto feeds = [&](const std::vector<std::string> &pins) {
        return std::ranges::any_of(pins, [&](const std::string &pin) {
            const auto layout = std::ranges::find(model.layouts, all.layouts[*all.of(pin)], &Layout::id);
            const bool rail = layout != model.layouts.end() && std::ranges::any_of((*layout)->rails, [&](const auto &one) { return one.second == net->id; });
            return rail || gives(*model.netlist, pin);
        });
    };
    const auto left = side(from), right = side(to);
    return feeds(right) && !feeds(left) ? left : right;
}

std::vector<WireStock> wire_stock(const WireList &list) {
    std::vector<WireStock> result;
    for (const auto &row : list.rows) {
        auto same = std::ranges::find(result, row.colour, &WireStock::colour);
        if (same == result.end())
            same = result.insert(result.end(), {.colour = row.colour});
        ++same->count;
        same->unknown += row.length ? 0 : 1;
        same->length += row.spare().value_or(0);
    }
    return result;
}

std::string wiring_csv(const Model &model, const Stop &stop) {
    const bool metric = model.units == Units::mm;
    const std::string unit = metric ? " (mm)" : " (in)";
    auto text = csv::line({"From", "To", "Net", "Colour", "Length" + unit, "With spare" + unit, "Notes"});
    auto whole = model;
    adopt_parts(whole);
    const auto list = wire_list(model, stop);
    const auto said = [&](const std::string &pin) {
        const auto *part = part_named(*whole.netlist, designator_of(pin));
        const auto found = std::ranges::find(part->pins, number_of_pin(pin), &Pin::number);
        return csv::field(pin + (found->name.empty() || found->name == found->number ? "" : " (" + found->name + ")"));
    };
    const auto size = [&](std::optional<double> length) { return length ? stock::decimals(metric ? std::round(*length * 10) / 10 : *length / 25.4) : std::string(); };
    for (const auto &row : list->rows) {
        std::string note = row.typed ? "length typed" : row.length ? "" : "no length: a pin is not in the model";
        for (const auto &joint : row.open_ended)
            note += (note.empty() ? "" : "; ") + joint + " slides without a limit";
        if (const auto *cable = cable_with(list->cables, row.from, row.to))
            note += (note.empty() ? "" : "; ") + std::string("in ") + cable->cable.name + (row.how == "chain" ? ", through a cable chain" : "");
        const auto *net = net_with(*whole.netlist, row.net);
        text += csv::line({said(row.from), said(row.to), csv::field(shown_name(*net)), row.colour, size(row.length), size(row.spare()), csv::field(note)});
    }
    return text;
}

} // namespace core::electronics
