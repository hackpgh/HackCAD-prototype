/**
 * @file
 * From a wish, this pin on that controller, to the connections of the circuit.
 */
#include "core/electronics/pin_assign.h"

#include "core/electronics/board_shape.h"
#include "core/electronics/boards.h"
#include "core/electronics/copper.h"
#include "core/electronics/flat.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/loose_wires.h"
#include "core/electronics/model_parts.h"
#include "core/electronics/placed.h"
#include "core/electronics/wiring.h"
#include "core/kernel/motion.h"
#include "core/library/insert_commands.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using Point = kernel::Point2;
constexpr double GRID = 2.54;      ///< Steps in which a free place on a board is looked for, in mm.
constexpr double ROOM = 1;         ///< Left free round a part that is put on a board.
constexpr double BESIDE = 5;       ///< Between two parts in the model.
constexpr int MOST_STEPS = 100;    ///< On each side of the controller.

std::string pin_of(const std::string &designator, std::string_view number) { return designator + "." + std::string(number); }

std::string part_of(const std::string &pin) { return std::string(designator_of(pin)); }

FlatBox round(const std::vector<Point> &outline) {
    FlatBox box{{std::numeric_limits<double>::max(), std::numeric_limits<double>::max()}, {std::numeric_limits<double>::lowest(), std::numeric_limits<double>::lowest()}};
    for (const auto &point : outline) {
        box.low = {std::min(box.low.x, point.x), std::min(box.low.y, point.y)};
        box.high = {std::max(box.high.x, point.x), std::max(box.high.y, point.y)};
    }
    return box;
}

/** A place for a new part on a milled board, as near to another part as can be; beside the board when it is full. */
struct FreeSpot {
    Point at;
    bool beside = false;
};
FreeSpot free_spot(const Model &model, const Layout &layout, const library::Part &part, const std::string &near_to) {
    const auto size = round(part.electronic->outline);
    const auto placed = placed_parts(model, layout);
    std::vector<FlatBox> taken;
    for (const auto &one : placed)
        taken.push_back(round(one.outline));
    const auto there = std::ranges::find(placed, near_to, &PlacedPart::part);
    const Point start = there == placed.end() ? Point{} : there->spot.at;
    const auto shape = shape_of(model, layout);
    const auto *form = std::get_if<BoardShape>(&shape);
    const auto outer = form ? form->outer.corners : std::vector<Point>();
    const auto fits = [&](Point at) {
        const FlatBox box{{at.x + size.low.x - ROOM, at.y + size.low.y - ROOM}, {at.x + size.high.x + ROOM, at.y + size.high.y + ROOM}};
        const std::array<Point, 4> corners{{{box.low.x, box.low.y}, {box.high.x, box.low.y}, {box.high.x, box.high.y}, {box.low.x, box.high.y}}};
        const auto on = [&](const std::vector<Point> &line, Point corner) { return inside(line, corner); };
        if (!std::ranges::all_of(corners, [&](Point corner) { return on(outer, corner); }))
            return false;
        if (form && std::ranges::any_of(form->cut_outs, [&](const Rim &hole) { return overlap(hole.corners, {corners.begin(), corners.end()}); }))
            return false;
        return std::ranges::none_of(taken, [&](const FlatBox &other) {
            return box.low.x < other.high.x && other.low.x < box.high.x && box.low.y < other.high.y && other.low.y < box.high.y;
        });
    };
    if (!outer.empty()) {
        std::optional<Point> best;
        double nearest = std::numeric_limits<double>::max();
        for (int i = -MOST_STEPS; i <= MOST_STEPS; ++i)
            for (int k = -MOST_STEPS; k <= MOST_STEPS; ++k) {
                const auto far_off = std::hypot(i * GRID, k * GRID);
                const Point at{start.x + i * GRID, start.y + k * GRID};
                if (far_off < nearest && fits(at)) {
                    nearest = far_off;
                    best = at;
                }
            }
        if (best)
            return {.at = *best};
    }
    auto all = outer.empty() ? FlatBox{} : round(outer);
    for (const auto &one : taken)
        all.high.x = std::max(all.high.x, one.high.x);
    return {.at = {all.high.x - size.low.x + GRID, 0}, .beside = true};
}

/** Where a body stands, in the axes of its part of the project. */
kernel::Motion place_of(const Feature &feature) {
    kernel::Motion place;
    const auto at = feature.params.find("at");
    const auto *numbers = at == feature.params.end() ? nullptr : at->second.as<json::Array>();
    const auto number = [&](std::size_t i) { return *(*numbers)[i].as<double>(); };
    if (numbers && numbers->size() == 12) {
        for (std::size_t i = 0; i < 9; ++i)
            place.turn[i] = number(i);
        place.shift = {number(9), number(10), number(11)};
    }
    return place;
}

/** Inserts a part of the model beside the body of another: as a part of its own when that one is alone in its part of the project. */
std::variant<Applied, Refusal> insert_beside(const Model &model, const library::Part &part, const std::string &body, double away) {
    for (const auto &in : model.parts)
        for (const auto &feature : in->features) {
            if (feature->id != body)
                continue;
            auto place = place_of(*feature);
            place.shift = kernel::applied(place, {away, 0, 0});
            json::Array at;
            for (const auto one : place.turn)
                at.push_back({one});
            for (const auto one : {place.shift.x, place.shift.y, place.shift.z})
                at.push_back({one});
            json::Object args{{"file", {part.text}}, {"at", {std::move(at)}}};
            if (in->features.size() > 1 || stances(model).paths.contains(in->id)) // one that is placed takes the new one along
                args.emplace("into", in->id);
            return library_commands::insert_part(model, {std::move(args)});
        }
    return Refusal{"The model has no body " + body + "."};
}

/** Adds a library part to the circuit where another one is: on its board, beside it in the model, or in the circuit alone. */
std::variant<std::string, Refusal> add_beside(Applied &result, const std::string &library, const std::string &beside) {
    auto &model = result.model;
    const auto part = electronic_part(model, library);
    if (!part)
        return Refusal{"The library has no part " + library + "."};
    const auto &one = *part_named(*model.netlist, beside);
    const auto take = [&](std::variant<Applied, Refusal> made) -> std::optional<Refusal> {
        if (const auto *refused = std::get_if<Refusal>(&made))
            return *refused;
        auto &applied = std::get<Applied>(made);
        model = std::move(applied.model);
        return std::nullopt;
    };
    const auto last = [&] { return model.netlist->parts.back().designator; };
    if (!one.body.empty()) {
        const auto there = electronic_part(model, one.library);
        const double away = round(there->electronic->outline).high.x - round(part->electronic->outline).low.x + BESIDE;
        if (auto refused = take(insert_beside(model, *part, one.body, away)))
            return *refused;
        adopt_parts(model);
        const auto body = "library_part-";
        const auto found = std::ranges::find_if(model.netlist->parts.rbegin(), model.netlist->parts.rend(),
                                                [&](const Part &added) { return added.library == library && added.body.starts_with(body); });
        return found == model.netlist->parts.rend() ? std::variant<std::string, Refusal>(Refusal{"The part could not be added."}) : found->designator;
    }
    const auto layout = std::ranges::find(model.layouts, PinPlaces(model).layout_of(beside), &Layout::id);
    if (layout != model.layouts.end() && !is_proto_board((*layout)->type)) {
        const auto spot = free_spot(model, **layout, *part, beside);
        const json::Object args{{"layout", {(*layout)->id}}, {"library", {library}}, {"x", {spot.at.x}}, {"y", {spot.at.y}}};
        if (auto refused = take(place_on_board(model, {args})))
            return *refused;
        if (spot.beside)
            result.notices.push_back("The board has no free place for " + last() + ", so it lies beside it.");
        return last();
    }
    auto added = part_to_place(result, {json::Object{{"library", {library}}}});
    if (const auto *name = std::get_if<std::string>(&added); name && layout != model.layouts.end())
        result.notices.push_back("Put " + *name + " on the board where you want it.");
    return added;
}

/** The pins that a wire goes to from another one. */
std::vector<std::string> wired_to(const Netlist &netlist, const std::string &pin) {
    std::vector<std::string> others;
    for (const auto &wire : netlist.wires)
        if (wire.from == pin || wire.to == pin)
            others.push_back(wire.from == pin ? wire.to : wire.from);
    return others;
}

/** Takes pins off the net of the first one. */
std::optional<Refusal> leave(Model &model, const std::string &pin) {
    auto netlist = *model.netlist;
    if (auto refused = take_off_net(model, netlist, net_of(netlist, pin)->id, {pin}))
        return refused;
    model.netlist = std::make_shared<const Netlist>(std::move(netlist));
    return std::nullopt;
}

/** Whether several parts want the pin of a controller that a pin is on, as on I²C: then only this one moves. */
bool on_shared(const PinBook &book, const std::string &pin, const std::string &on) {
    const auto *net = net_of(book.netlist(), on);
    return net && net == net_of(book.netlist(), pin) && book.wants_on(*net).size() > 1;
}

std::optional<Refusal> join(Model &model, const std::string &from, const std::string &to, Draw draw = Draw::without_place) {
    const auto made = add_wire_between(model, from, to, {}, draw);
    if (const auto *refused = std::get_if<Refusal>(&made))
        return *refused;
    return std::nullopt;
}

/** Moves what is on one pin of a controller to another, or takes one of several parts there along alone. */
std::optional<Refusal> move(Model &model, const std::string &pin, const std::string &from, const std::string &to) {
    const bool alone = !on_shared(PinBook(model), pin, from);
    const auto &leaves = alone ? from : pin;
    const auto wires = wired_to(*model.netlist, leaves);
    std::string stays = pin;
    if (alone && net_of(*model.netlist, pin) != net_of(*model.netlist, from)) { // a resistor is between them
        const auto &pins = net_of(*model.netlist, from)->pins;
        stays = *std::ranges::find_if(pins, [&](const std::string &one) { return one != from; });
    }
    if (auto refused = leave(model, leaves))
        return refused;
    if (alone) {
        auto netlist = *model.netlist;
        for (auto &name : netlist.names)
            if (name.pin == from)
                name.pin = to;
        model.netlist = std::make_shared<const Netlist>(std::move(netlist));
        for (const auto &other : wires)
            if (auto refused = join(model, other, to, Draw::always))
                return refused;
    }
    if (!alone || wires.empty())
        return join(model, stays, to, wires.empty() ? Draw::without_place : Draw::always);
    return std::nullopt;
}

/** The refusal for a part that cannot be put onto a pin of a controller at all. */
std::optional<Refusal> not_for_controller(const PinBook &book, const std::string &pin) {
    if (!has_pin(book.netlist(), pin))
        return Refusal{"The circuit has no pin " + pin + "."};
    if (book.is_controller(*part_named(book.netlist(), designator_of(pin))))
        return Refusal{book.said(pin) + " is a pin of a controller. Pick the pin of the part that goes to it."};
    if (const auto *net = net_of(book.netlist(), pin); net && book.is_power(*net))
        return Refusal{book.said(pin) + " is on " + shown_name(*net) + ", which carries the supply or the ground. A pin that a program uses must not be on it."};
    return std::nullopt;
}

/** Why a pin of a controller cannot take what `pin` wants. */
std::optional<Refusal> not_there(const PinBook &book, const std::string &pin, const std::vector<Want> &wants, const std::string &to) {
    const auto &controller = *part_named(book.netlist(), designator_of(to));
    const std::string ability = wants.empty() ? "out" : wants.front().ability;
    for (const auto &want : wants)
        if (auto reason = book.unfit(to, want))
            return Refusal{*reason + book.offer(controller, want.ability)};
    if (wants.empty() && !book.programmed(to))
        return Refusal{book.label(to) + " is no pin that a program can use." + book.offer(controller, ability)};
    if (const auto reserved = book.facts(to).reserved; !reserved.empty())
        return Refusal{book.label(to) + " must stay free: " + reserved + "." + book.offer(controller, ability)};
    if (book.in_use(to) && !book.shared(to, ability))
        return Refusal{book.label(to) + " is already used by " + book.user_of(to) + "." + book.offer(controller, ability)};
    if (const auto *net = net_of(book.netlist(), pin); net && net == net_of(book.netlist(), to))
        return Refusal{book.said(pin) + " is on " + book.label(to) + " already."};
    return std::nullopt;
}

/** The first free pin that can do all that is wanted, one that can do little else, so that the others stay free for parts that need them. */
std::string best_pin(const PinBook &book, const Part &controller, const std::vector<Want> &wants) {
    auto pins = book.fitting(controller, wants.empty() ? "out" : wants.front().ability);
    std::erase_if(pins, [&](const std::string &one) {
        return book.in_use(one) || std::ranges::any_of(wants, [&](const Want &want) { return !book.facts(one).can_do(want.ability); });
    });
    std::ranges::stable_sort(pins, {}, [&](const std::string &one) {
        const auto facts = book.facts(one);
        return std::pair(!facts.note.empty(), facts.can.size());
    });
    return pins.empty() ? std::string() : pins.front();
}

/** The two pins of a controller for I²C. */
struct Bus {
    std::string sda, scl;
};

/** The first pin of a part that wants something. */
std::string wanting(const PinBook &book, const Part &part, std::string_view ability) {
    for (const auto &one : part.pins)
        if (const auto pin = pin_of(part.designator, one.number); book.facts(pin).needs == ability)
            return pin;
    return {};
}

/** The bus that a controller has already, else two free pins that belong together, else nothing. */
std::optional<Bus> bus_of(const PinBook &book, const Part &controller) {
    for (const auto &part : book.netlist().parts) {
        const Bus bus{book.controller_pin_of(wanting(book, part, "sda")), book.controller_pin_of(wanting(book, part, "scl"))};
        if (designator_of(bus.sda) == controller.designator && designator_of(bus.scl) == controller.designator)
            return bus;
    }
    const auto free = [&](const std::string &pin) { return book.facts(pin).reserved.empty() && !book.in_use(pin); };
    std::optional<Bus> best;
    std::pair<bool, std::size_t> least;
    for (std::size_t i = 0; i < controller.pins.size(); ++i) {
        const auto sda = pin_of(controller.designator, controller.pins[i].number);
        if (!book.facts(sda).can_do("sda") || !free(sda))
            continue;
        // The next pin with a clock belongs to the same bus on every board whose buses have fixed pins.
        const auto next = std::ranges::find_if(controller.pins.begin() + std::ptrdiff_t(i) + 1, controller.pins.end(),
                                               [&](const Pin &one) { return book.facts(pin_of(controller.designator, one.number)).can_do("scl"); });
        if (next == controller.pins.end())
            continue;
        const auto scl = pin_of(controller.designator, next->number);
        const std::pair worth{!book.facts(sda).note.empty() || !book.facts(scl).note.empty(), book.facts(sda).can.size() + book.facts(scl).can.size()};
        if (free(scl) && (!best || worth < least)) {
            best = Bus{sda, scl};
            least = worth;
        }
    }
    return best;
}

std::string free_input(const PinBook &book, const Part &adc) {
    for (const char *input : {"AIN0", "AIN1", "AIN2", "AIN3"})
        if (const auto pin = pin_of(adc.designator, input); has_pin(book.netlist(), pin) && !net_of(book.netlist(), pin))
            return pin;
    return {};
}

/** Gives an ADC an address that no other one on its bus has: by its pin ADDR (TI, ADS1115 data sheet, 7.5.1.1: GND, VDD and SCL first). */
std::optional<Refusal> give_address(Model &model, const std::string &adc, const Bus &bus) {
    const PinBook book(model);
    const auto &netlist = book.netlist();
    std::vector<std::string> used; // the pin that ADDR goes to
    const auto same = [&](const std::string &one, const std::string &other) { return net_of(netlist, one) && net_of(netlist, one) == net_of(netlist, other); };
    for (const auto &part : netlist.parts) {
        if (part.library != ADC || part.designator == adc || !same(pin_of(part.designator, "SDA"), bus.sda))
            continue;
        const auto address = pin_of(part.designator, "ADDR");
        std::string goes_to;
        for (const char *to : {"VIN", "SCL"})
            if (same(address, pin_of(part.designator, to)))
                goes_to = to;
        used.push_back(goes_to);
    }
    for (const std::string to : {"", "VIN", "SCL"})
        if (std::ranges::find(used, to) == used.end())
            return to.empty() ? std::nullopt : join(model, pin_of(adc, "ADDR"), pin_of(adc, to));
    return Refusal{"There are 3 ADC modules on this I²C bus already, which is as many as HackCAD gives an address."};
}

/** The ends of the resistance whose wiper is `pin`, such as a potentiometer or one axis of a stick. */
std::vector<std::string> ends_of(const PinBook &book, const std::string &pin) {
    const auto &part = *part_named(book.netlist(), designator_of(pin));
    const auto group = [](std::string_view number) {
        const auto dash = number.rfind('-');
        return dash == std::string_view::npos ? std::string_view() : number.substr(0, dash);
    };
    std::vector<std::string> ends;
    for (const auto &one : part.pins)
        if (one.name.starts_with("end") && group(one.number) == group(number_of_pin(pin)))
            ends.push_back(pin_of(part.designator, one.number));
    return ends;
}

/** Wires an analog part to an ADC on the I²C bus of a controller, which is added when there is none with a free input. */
std::variant<std::string, Refusal> assign_over_adc(Applied &result, const std::string &pin, const std::string &controller) {
    auto &model = result.model;
    std::string adc, input;
    bool wired = false;
    {
        const PinBook book(model);
        for (const auto &part : book.netlist().parts) {
            if (part.library != ADC)
                continue;
            const auto data = book.controller_pin_of(pin_of(part.designator, "SDA"));
            const bool mine = designator_of(data) == controller, nobodys = data.empty() && !net_of(book.netlist(), pin_of(part.designator, "SCL"));
            if (const auto open = free_input(book, part); !open.empty() && (mine || (nobodys && adc.empty()))) {
                adc = part.designator;
                input = open;
                wired = mine;
                if (mine)
                    break;
            }
        }
    }
    const bool is_new = adc.empty();
    if (is_new) {
        const auto added = add_beside(result, ADC, controller);
        if (const auto *refused = std::get_if<Refusal>(&added))
            return *refused;
        adc = std::get<std::string>(added);
        input = free_input(PinBook(model), *part_named(*model.netlist, adc));
    }
    if (!wired) {
        const PinBook book(model);
        const auto &part = *part_named(*model.netlist, controller);
        const auto bus = bus_of(book, part);
        const auto supply = supply_pin(book, part), ground = ground_pin(book, part);
        if (!bus)
            return Refusal{controller + " has no analog input free, and no two pins for I²C, to which an ADC could be connected. Free some pins first."};
        if (supply.empty() || ground.empty())
            return Refusal{"HackCAD does not know the supply pin of " + book.said_part(controller) + ", so it cannot connect an ADC."};
        const auto words = "SDA to " + book.label(bus->sda) + ", SCL to " + book.label(bus->scl);
        const auto who = book.said_part(designator_of(pin)), what = book.said_part(adc);
        for (const auto &[from, to] : {std::pair(pin_of(adc, "SDA"), bus->sda), std::pair(pin_of(adc, "SCL"), bus->scl)})
            if (auto refused = join(model, from, to))
                return *refused;
        for (const auto &[from, to] : {std::pair(pin_of(adc, "VIN"), supply), std::pair(pin_of(adc, "GND1"), ground)})
            if (auto refused = feed(model, from, to))
                return *refused;
        if (auto refused = give_address(model, adc, *bus))
            return *refused;
        result.notices.push_back((is_new ? "An ADC was added for " + who + " and connected over I²C: " : "The ADC " + what + " was connected over I²C for " + who + ": ") + words + ".");
    }
    const auto ends = ends_of(PinBook(model), pin);
    for (std::size_t i = 0; i < ends.size() && i < 2; ++i)
        if (!net_of(*model.netlist, ends[i]))
            if (auto refused = feed(model, ends[i], pin_of(adc, i == 0 ? "VIN" : "GND1")))
                return *refused;
    if (auto refused = join(model, pin, input))
        return *refused;
    return input;
}

} // namespace

std::string supply_pin(const PinBook &book, const Part &controller) {
    const auto volts = controller.ratings.logic_voltage;
    const std::string_view begins = volts && *volts > 4 ? "5V" : "3V3";
    const auto found = volts ? std::ranges::find_if(controller.pins, [&](const Pin &pin) { return pin.role == "supply" && (pin.name.starts_with(begins) || pin.number.starts_with(begins)); })
                             : controller.pins.end();
    return found == controller.pins.end() || !book.facts(controller.designator + "." + found->number).reserved.empty() ? std::string() : pin_of(controller.designator, found->number);
}

std::string ground_pin(const PinBook &, const Part &controller) {
    const auto found = std::ranges::find(controller.pins, "ground", &Pin::role);
    return found == controller.pins.end() ? std::string() : pin_of(controller.designator, found->number);
}

std::optional<Refusal> feed(Model &model, const std::string &from, const std::string &to) {
    const auto *net = net_of(*model.netlist, from);
    return net && net == net_of(*model.netlist, to) ? std::nullopt : join(model, from, to);
}

std::variant<std::string, Refusal> assign(Applied &result, const std::string &pin, const std::string &to) {
    auto &model = result.model;
    if (!model.netlist)
        return Refusal{"The project has no circuit yet. Place a controller first."};
    std::string target = to, from;
    {
        const PinBook book(model);
        if (auto refused = not_for_controller(book, pin))
            return *refused;
        const auto *alone = part_named(book.netlist(), to);
        const auto *controller = alone ? alone : has_pin(book.netlist(), to) ? part_named(book.netlist(), designator_of(to)) : nullptr;
        if (!controller)
            return Refusal{"The circuit has no pin " + to + "."};
        if (!book.is_controller(*controller))
            return Refusal{book.said_part(controller->designator) + " is no controller that HackCAD knows the pins of."};
        const auto wants = book.wants_of(pin);
        from = book.controller_pin_of(pin);
        if (alone) {
            if (designator_of(from) == controller->designator)
                return Refusal{book.said(pin) + " is on " + book.label(from) + " already."};
            target = best_pin(book, *controller, wants);
            if (target.empty() && (wants.size() != 1 || wants.front().ability != "analog"))
                return Refusal{book.said_part(controller->designator) + " has no free pin for " + book.said(pin) + "."};
        } else if (auto refused = not_there(book, pin, wants, target))
            return *refused;
    }
    if (target.empty()) {
        if (!from.empty())
            if (auto refused = unassign(result, pin))
                return *refused;
        return assign_over_adc(result, pin, part_of(to));
    }
    if (auto refused = from.empty() ? join(model, pin, target) : move(model, pin, from, target))
        return *refused;
    return target;
}

std::optional<Refusal> unassign(Applied &result, const std::string &pin) {
    auto &model = result.model;
    if (!model.netlist || !has_pin(*model.netlist, pin))
        return Refusal{"The circuit has no pin " + pin + "."};
    const PinBook book(model);
    const auto on = book.controller_pin_of(pin);
    if (on.empty())
        return Refusal{book.said(pin) + " is on no pin of a controller."};
    if (on_shared(book, pin, on))
        return leave(model, pin);
    if (auto refused = leave(model, on))
        return refused;
    auto netlist = *model.netlist;
    std::erase_if(netlist.names, [&](const CodeName &name) { return name.pin == on; });
    model.netlist = std::make_shared<const Netlist>(std::move(netlist));
    return std::nullopt;
}

std::size_t to_route(const Model &model) {
    std::size_t open = 0;
    if (!model.netlist)
        return open;
    for (const auto &layout : model.layouts) {
        if (is_proto_board(layout->type)) {
            const auto wiring = wiring_of(model.netlist.get(), *layout);
            open += std::size_t(std::ranges::count(wiring.connections, false, &Connection::made));
            continue;
        }
        const auto placed = placed_parts(model, *layout);
        // A connection to a part that is not on the board is a wire of the wiring list.
        open += std::size_t(std::ranges::count_if(differences(model, placed, copper_of(*layout, placed)).open, [](const Airwire &one) { return one.start && one.end; }));
    }
    return open;
}

std::string to_route_notice(const Model &model) {
    const auto open = to_route(model);
    return open == 0 ? std::string() : open == 1 ? "1 connection is still to route." : std::to_string(open) + " connections are still to route.";
}

} // namespace core::electronics
