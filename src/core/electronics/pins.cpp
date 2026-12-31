/**
 * @file
 * Which pin can do what, and why not.
 */
#include "core/electronics/pins.h"

#include "core/electronics/placed.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

constexpr std::size_t MOST_OFFERED = 12;

/** What a part needs, for a sentence. */
std::string wanted_words(std::string_view ability) {
    if (ability == "in")
        return "an input";
    if (ability == "out")
        return "an output";
    if (ability == "analog")
        return "an analog input";
    if (ability == "pwm")
        return "an output with PWM";
    if (ability == "interrupt")
        return "an input with an interrupt";
    return ability == "sda" ? "a pin for I²C data (SDA)" : "a pin for the I²C clock (SCL)";
}

bool is_number(std::string_view text) {
    return !text.empty() && std::ranges::all_of(text, [](char c) { return c >= '0' && c <= '9'; });
}

/** `GPIO8` as `GPIO 8`; `D9` stays, as boards print it. */
std::string spaced(const std::string &name) {
    constexpr std::string_view GPIO = "GPIO";
    return name.starts_with(GPIO) && is_number(std::string_view(name).substr(GPIO.size())) ? "GPIO " + name.substr(GPIO.size()) : name;
}

} // namespace

std::shared_ptr<const library::Part> PinBook::library(const Part &part) const {
    const auto known = m_parts.find(part.library);
    if (known != m_parts.end())
        return known->second;
    auto found = electronic_part(m_model, part.library);
    const auto *built_in = library::find_part(library::builtin_library(), part.library);
    const auto says = [](const library::Electronic &one) {
        return std::ranges::any_of(one.facts, [](const auto &facts) { return !facts.can.empty() || !facts.needs.empty() || !facts.signal.empty(); });
    };
    const auto powered = [](const library::Electronic &one) { return !one.rules.empty() || std::ranges::any_of(one.facts, [](const auto &facts) { return !facts.power.empty(); }); };
    const auto newer = [&](const auto &told) { return !told(*found->electronic) && told(*built_in->electronic); };
    if (found && built_in && built_in->electronic && (newer(says) || newer(powered)))
        found = std::shared_ptr<const library::Part>(std::shared_ptr<void>(), built_in);
    return m_parts.emplace(part.library, std::move(found)).first->second;
}

library::PinFacts PinBook::facts(std::string_view pin) const {
    const auto *part = part_named(netlist(), designator_of(pin));
    const auto known = part ? library(*part) : nullptr;
    const auto *facts = known ? known->electronic->facts_of(number_of_pin(pin)) : nullptr;
    return facts ? *facts : library::PinFacts();
}

bool PinBook::is_controller(const Part &part) const {
    const auto known = library(part);
    return known && known->electronic->is_controller();
}

const Pin *PinBook::pin(std::string_view pin) const {
    const auto *part = part_named(netlist(), designator_of(pin));
    if (!part)
        return nullptr;
    const auto found = std::ranges::find(part->pins, number_of_pin(pin), &Pin::number);
    return found == part->pins.end() ? nullptr : &*found;
}

bool PinBook::is_power(const Net &net) const {
    const auto feeds = [](const std::string &role) { return role == "supply" || role == "power" || role == "ground"; };
    return feeds(net.role) || std::ranges::any_of(net.pins, [&](const std::string &one) {
               const auto *known = pin(one);
               return known && feeds(known->role);
           });
}

std::vector<const Net *> PinBook::behind(const Net &net) const {
    std::vector<const Net *> result;
    for (const auto &one : net.pins) {
        const auto *part = part_named(netlist(), designator_of(one));
        if (!part || part->pins.size() != 2 || !facts(one).needs.empty())
            continue;
        const auto &other = part->pins.front().number == number_of_pin(one) ? part->pins.back() : part->pins.front();
        const auto *there = net_of(netlist(), part->designator + "." + other.number);
        if (there && there != &net && !is_power(*there))
            result.push_back(there);
    }
    return result;
}

std::vector<Want> PinBook::wants_on(const Net &net) const {
    if (is_power(net))
        return {};
    const auto direct = [&](const Net &one) {
        std::vector<Want> wants;
        for (const auto &there : one.pins)
            if (auto needs = facts(there).needs; !needs.empty())
                wants.push_back({there, std::move(needs)});
        return wants;
    };
    auto wants = direct(net);
    if (wants.empty())
        for (const auto *other : behind(net)) {
            const auto more = direct(*other);
            wants.insert(wants.end(), more.begin(), more.end());
        }
    return wants;
}

std::vector<Want> PinBook::wants_of(const std::string &pin) const {
    if (auto needs = facts(pin).needs; !needs.empty())
        return {{pin, std::move(needs)}};
    if (const auto *net = net_of(netlist(), pin))
        if (auto wants = wants_on(*net); !wants.empty())
            return wants;
    // A leg of a resistor that is on no net yet: what its other leg goes to.
    const auto *part = part_named(netlist(), designator_of(pin));
    if (!part || part->pins.size() != 2)
        return {};
    const auto &other = part->pins.front().number == number_of_pin(pin) ? part->pins.back() : part->pins.front();
    const auto *there = net_of(netlist(), part->designator + "." + other.number);
    return there ? wants_on(*there) : std::vector<Want>();
}

std::string PinBook::controller_pin_of(const std::string &pin) const {
    const auto on = [&](const Net &net) {
        const auto found = std::ranges::find_if(net.pins, [&](const std::string &one) { return one != pin && programmed(one); });
        return found == net.pins.end() ? std::string() : *found;
    };
    const auto *net = net_of(netlist(), pin);
    if (!net || is_power(*net))
        return {};
    if (auto found = on(*net); !found.empty())
        return found;
    for (const auto *other : behind(*net))
        if (auto found = on(*other); !found.empty())
            return found;
    return {};
}

bool PinBook::in_use(const std::string &pin) const { return !user_of(pin).empty(); }

std::string PinBook::user_of(const std::string &pin) const {
    const auto *net = net_of(netlist(), pin);
    if (!net)
        return {};
    // The part that wants the pin says more than the resistor before it.
    if (const auto wants = wants_on(*net); !wants.empty())
        return said(wants.front().pin);
    const auto other = std::ranges::find_if(net->pins, [&](const std::string &one) { return designator_of(one) != designator_of(pin); });
    return other == net->pins.end() ? std::string() : said(*other);
}

std::string PinBook::users_of(const std::string &pin) const {
    const auto *net = net_of(netlist(), pin);
    const auto others = net ? std::ranges::count_if(net->pins, [&](const std::string &one) { return designator_of(one) != designator_of(pin); }) : 0;
    return user_of(pin) + (others > 1 ? " and " + std::to_string(others - 1) + " more" : "");
}

bool PinBook::shared(const std::string &pin, const std::string &ability) const {
    if (ability != "sda" && ability != "scl")
        return false;
    const auto *net = net_of(netlist(), pin);
    const auto wants = net ? wants_on(*net) : std::vector<Want>();
    return !wants.empty() && std::ranges::all_of(wants, [&](const Want &want) { return want.ability == ability; });
}

std::optional<std::string> PinBook::unfit(const std::string &pin, const Want &want) const {
    const auto known = facts(pin);
    if (!known.reserved.empty())
        return label(pin) + " must stay free: " + known.reserved + ".";
    if (known.can_do(want.ability))
        return std::nullopt;
    const std::string can = known.can.empty() ? " is no pin that a program can use. " : known.can == std::vector<std::string>{"analog"} ? " is an analog input only. " : known.input_only() ? " is input only. " : " cannot do that. ";
    return label(pin) + can + said_part(designator_of(want.pin)) + " needs " + wanted_words(want.ability) + ".";
}

std::vector<std::string> PinBook::fitting(const Part &controller, const std::string &ability) const {
    std::vector<std::string> plain, noted;
    for (const auto &one : controller.pins) {
        const auto pin = controller.designator + "." + one.number;
        const auto known = facts(pin);
        if (known.can_do(ability) && known.reserved.empty() && (!in_use(pin) || shared(pin, ability)))
            (known.note.empty() ? plain : noted).push_back(pin);
    }
    plain.insert(plain.end(), noted.begin(), noted.end());
    return plain;
}

std::string PinBook::offer(const Part &controller, const std::string &ability) const {
    const auto pins = fitting(controller, ability);
    if (pins.empty())
        return " " + controller.designator + " has no free pin that fits.";
    std::string text = " Free pins that fit: ";
    for (std::size_t i = 0; i < pins.size() && i < MOST_OFFERED; ++i)
        text += (i ? ", " : "") + label(pins[i]);
    return text + (pins.size() > MOST_OFFERED ? " and " + std::to_string(pins.size() - MOST_OFFERED) + " more." : ".");
}

std::string PinBook::label(std::string_view reference) const {
    const auto *known = pin(reference);
    const std::string number(number_of_pin(reference));
    if (!known || !is_number(number))
        return spaced(number);
    if (known->name.empty() || known->name == number)
        return "pin " + number;
    const auto &pins = part_named(netlist(), designator_of(reference))->pins;
    const bool isShared = std::ranges::count(pins, known->name, &Pin::name) > 1; // as the grounds of a controller
    return spaced(known->name) + (isShared ? ", pin " + number : "");
}

std::string PinBook::said_part(std::string_view designator) const {
    const auto *part = part_named(netlist(), designator);
    const auto known = part ? library(*part) : nullptr;
    return std::string(designator) + (known ? " (" + known->name + ")" : "");
}

std::string PinBook::said(std::string_view reference) const {
    const auto designator = designator_of(reference);
    const auto *part = part_named(netlist(), designator);
    const auto known = part ? library(*part) : nullptr;
    return std::string(designator) + " " + label(reference) + (known ? " (" + known->name + ")" : "");
}

std::optional<Refusal> pins_refused(const PinBook &book, const std::string &from, const std::string &to) {
    for (const auto &pin : {from, to})
        if (const auto facts = book.facts(pin); !facts.reserved.empty())
            return Refusal{book.label(pin) + " of " + std::string(designator_of(pin)) + " must stay free: " + facts.reserved + "."};
    const auto *net = net_of(book.netlist(), from);
    if (!net)
        return std::nullopt;
    for (const auto &pin : {from, to}) {
        const auto controller = book.programmed(pin) ? pin : book.controller_pin_of(pin);
        const auto *on = controller.empty() ? nullptr : net_of(book.netlist(), controller);
        if (!on)
            continue;
        for (const auto &want : book.wants_on(*on))
            if (auto reason = book.unfit(controller, want))
                return Refusal{*reason + book.offer(*part_named(book.netlist(), designator_of(controller)), want.ability)};
    }
    return std::nullopt;
}

} // namespace core::electronics
