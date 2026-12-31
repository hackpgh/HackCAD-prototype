/**
 * @file
 * What is known of the pins of a circuit (R-ELEC-032 C1, C2): what each pin of a controller can do and what each pin of another part
 * wants of one, as their library parts say it from the sheets of the makers; which pin fits which; and the words for them.
 */
#pragma once

#include "core/electronics/netlist.h"
#include "core/library/electronic.h"
#include "core/library/part.h"
#include "core/model.h"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::electronics {

/** A pin that is to be connected to a controller, and the one of library::ABILITIES it wants. */
struct Want {
    std::string pin, ability;
};

/** The pins of a netlist with what their library parts say of them. */
class PinBook {
public:
    explicit PinBook(const Model &model) : m_model(model) {}

    /** The library part of a part of the circuit; null when nobody has it. */
    std::shared_ptr<const library::Part> library(const Part &part) const;
    /** What the maker states of a pin; nothing known for a pin that is not there. A project keeps old copies of parts, so the facts of the built-in one count when the copy has none. */
    library::PinFacts facts(std::string_view pin) const;
    bool is_controller(const Part &part) const;
    /** Whether a program can use the pin. */
    bool programmed(std::string_view pin) const { return !facts(pin).can.empty(); }

    /** The pins on a net that want something of a controller; when there are none, those behind a part with two pins such as a resistor. None for the supply and ground. */
    std::vector<Want> wants_on(const Net &net) const;
    /** What a pin wants itself, else what is on its net or behind it. */
    std::vector<Want> wants_of(const std::string &pin) const;
    /** The pin of a controller that a pin is connected to, directly or behind a part with two pins; empty for none. */
    std::string controller_pin_of(const std::string &pin) const;
    /** Whether a net carries the supply or the ground. */
    bool is_power(const Net &net) const;

    /** Whether something else is connected to a pin of a controller. */
    bool in_use(const std::string &pin) const;
    /** What is connected to it, for a sentence: `LS1 DIN (WS2812B strip)`; empty for nothing. */
    std::string user_of(const std::string &pin) const;
    /** The same for a list, with how many more pins of other parts are on its net: `S1 pin 2 (Push button) and 9 more`. */
    std::string users_of(const std::string &pin) const;
    /** Whether a pin that is in use may take one more with this want: the wires of I²C go to several parts. */
    bool shared(const std::string &pin, const std::string &ability) const;
    /** Why a pin of a controller cannot do what is wanted, as a sentence; nothing when it can. */
    std::optional<std::string> unfit(const std::string &pin, const Want &want) const;
    /** The pins of a controller that are free and can do it, those without a note first. */
    std::vector<std::string> fitting(const Part &controller, const std::string &ability) const;
    /** They as the end of a refusal: ` Free pins that fit: GPIO 4, GPIO 13.` */
    std::string offer(const Part &controller, const std::string &ability) const;

    /** `GPIO 8`, `anode`, `pin 1` for one without a name, or `GND, pin 6` where a part has several of a name. */
    std::string label(std::string_view pin) const;
    /** `U1 GPIO 8 (ESP32 DevKitC V4)`. */
    std::string said(std::string_view pin) const;
    /** `D1 (Red LED)`. */
    std::string said_part(std::string_view designator) const;

    const Netlist &netlist() const { return *m_model.netlist; }

private:
    const Pin *pin(std::string_view pin) const;
    /** The nets on the other side of the parts with two pins on a net, unless those carry the supply or the ground. */
    std::vector<const Net *> behind(const Net &net) const;

    const Model &m_model;
    mutable std::map<std::string, std::shared_ptr<const library::Part>, std::less<>> m_parts;
};

/** Why a wire cannot join these two pins: a pin that must stay free, or one that cannot do what is on the other side. The netlist has them joined already. */
std::optional<Refusal> pins_refused(const PinBook &book, const std::string &from, const std::string &to);

} // namespace core::electronics
