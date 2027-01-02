/**
 * @file
 * The netlist of a project as the document keeps it (A-ELEC-1 K1, M-ELEC-1, R-ELEC-001): its electronic parts with their pins and
 * ratings, and its nets, each a set of pins. Layouts (M-ELEC-2) only place parts and hold wires; connections live here alone.
 */
#pragma once

#include "core/json.h"
#include "core/kernel/kernel.h"
#include "core/refusal.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace core::electronics {

/** The most a netlist may hold; a file with more is refused, so that a broken or hostile one cannot stall HackCAD. */
inline constexpr std::size_t MOST_PARTS = 10000, MOST_PINS = 1000, MOST_NETS = 50000, LONGEST_NAME = 64;
/** The longest wire that can be typed, in mm. */
inline constexpr double LONGEST_WIRE = 100000;

/** One pin of an electronic part (R-ELEC-001 C2). */
struct Pin {
    std::string number; ///< Unique in its part, such as `1` or `D9`; a net names the pin as `<designator>.<number>`.
    std::string name;   ///< Such as `anode`; may be empty.
    std::string role;   ///< Such as `power`, `ground`, `input`, `output` or `passive`; may be empty.

    bool operator==(const Pin &) const = default;
};

/** The ratings of R-ELEC-001 C2, in volts and amperes; nothing where the library part does not know one. */
struct Ratings {
    std::optional<double> logic_voltage, max_pin_current, forward_voltage, forward_current;
    std::optional<bool> inductive, polarity; ///< Polarity: whether the part must be put in one way round.
    std::optional<double> voltage_rating;

    bool operator==(const Ratings &) const = default;
};

/** An electronic part of the project (M-ELEC-1). */
struct Part {
    std::string designator; ///< Such as `R1`: its prefix and a number (R-ELEC-001 C4); unique in the project.
    std::string prefix;     ///< Of its library part, such as `R` or `LDR`.
    std::string library;    ///< The ID of its library part.
    std::string value;      ///< Such as `220 Ω`; may be empty.
    std::vector<Pin> pins;
    Ratings ratings;
    std::string body = {};     ///< The feature `library_part` that is this part in the model; empty for one that is only in the circuit or on a board.
    json::Object unknown = {}; ///< Fields that this HackCAD does not know, as they were read.
};

/** A set of pins that are connected (R-ELEC-001 C3). */
struct Net {
    std::string id;   ///< Such as `net-3`; it never changes, and the older one survives a merge (C6).
    std::string name; ///< Given by the member, such as `5V`; empty for a net without one, which is shown as `N<number>`.
    std::string role; ///< `supply`, `ground` or `signal`.
    std::vector<std::string> pins; ///< As `<designator>.<number>`, in the order they joined.
    json::Object unknown = {};     ///< As in Part.
};

/** A wire between two pins that no board makes (M-ELEC-1 F7), as a member connected them. It says how they are wired; that they are connected, their net says. */
struct LooseWire {
    std::string from, to;         ///< As `<designator>.<number>`.
    std::optional<double> length; ///< In mm, as the member typed it (R-ELEC-031 C5); nothing for the one worked out.
};

/** The name that a member gave a pin of a controller in the program (R-ELEC-033 C6). */
struct CodeName {
    std::string pin, name;
};

/** A cable between two connectors (R-ELEC-037 C1): a bundle of wires with a thickness, which must not be bent tighter than its maker allows. */
struct Cable {
    std::string id;       ///< `cable-1`.
    std::string name;     ///< Such as `Display cable`.
    std::string from, to; ///< A pin of each connector, as `<designator>.<number>`; they are of two parts.
    double thickness = 0; ///< In mm.
    std::optional<double> bend = {}; ///< The smallest radius it may be bent to, from its data sheet; nothing while nobody knows it.
    std::string way = {};            ///< How it travels when a joint moves one end (C4): `free`, `chain`, or empty while nobody said.
    std::vector<kernel::Vec3> points = {}; ///< Where it goes between the connectors, in the axes of the part of the project that `from` is in.
};

/** The one netlist of a project (A-ELEC-1 K1). */
struct Netlist {
    std::string id;            ///< `netlist-1`; the layouts name it.
    std::vector<Part> parts;   ///< In the order they were added.
    std::vector<Net> nets;     ///< Likewise; a merged net keeps the place of the older one.
    std::vector<LooseWire> wires = {};
    std::vector<CodeName> names = {}; ///< Of the pins that do not go by the name worked out.
    std::vector<Cable> cables = {};
    json::Object unknown = {}; ///< As in Part.
};

/** The name of a net as people see it: its given name, or `N` and the number of its ID. */
std::string shown_name(const Net &net);
/** The same for a net by its ID; the ID itself when there is no such net. */
std::string shown_name(const Netlist &netlist, const std::string &net);

/** How many connections a net counts as (R-ELEC-001 C5): one less than its pins, and none when it has none. */
std::size_t connections(const Net &net);

/** Those of all nets of a netlist. */
std::size_t connections(const Netlist &netlist);

/** The part with a designator; null when there is none. */
const Part *part_named(const Netlist &netlist, std::string_view designator);

/** The part of a pin given as `<designator>.<number>`, and the number. */
std::string_view designator_of(std::string_view pin);
std::string_view number_of_pin(std::string_view pin);

/** Takes a part out of a netlist with its pins, wires and names; a net with a name stays (R-ELEC-001 C9). */
void erase_part(Netlist &netlist, const std::string &designator);

/** Why a name cannot be one in a program: it has letters, digits and `_`, and begins with a letter (R-ELEC-033 C6). */
std::optional<std::string> code_name_problem(std::string_view name);

/** The net that holds a pin, given as `<designator>.<number>`; null when the pin is on none. */
const Net *net_of(const Netlist &netlist, std::string_view pin);

/** The net of a role with the most pins, the older one when two have as many; null when there is none (R-ELEC-003 C7). */
const Net *largest_net(const Netlist &netlist, std::string_view role);

/** Whether a pin, as `<designator>.<number>`, is one of a part of the netlist. */
bool has_pin(const Netlist &netlist, std::string_view pin);

/** The designator for a new part with a prefix: the prefix and the lowest number that no part has (R-ELEC-001 C4). */
std::string free_designator(const Netlist &netlist, std::string_view prefix);

/** Why a prefix (letters, as `LDR`) cannot be used; nothing when it can. */
std::optional<std::string> prefix_problem(std::string_view prefix);

/** Why a pin number (letters, digits, `+`, `-` and `_`, as `D9` or `GND1`) cannot be used; nothing when it can. */
std::optional<std::string> pin_problem(std::string_view number);

/** A list of texts, such as the pins of a net, as a JSON array. */
json::Value text_list(const std::vector<std::string> &texts);

/** The ratings as an object with every key (R-ELEC-002 C4): null for those that are not known. */
json::Object ratings_json(const Ratings &ratings);

/** Reads ratings that the schema has checked; keys that are missing or null are not known. */
Ratings ratings_of(const json::Value *value);

/** Reads pins that the schema has checked. */
std::vector<Pin> pins_of(const json::Value *value);

/** The netlist as the document writes it: `netlist` in the schema. */
json::Value to_json(const Netlist &netlist);

/**
 * Reads what to_json() gave, which the schema has checked already, and refuses what the schema cannot see (check()).
 */
std::variant<Netlist, Refusal> netlist_of(const json::Value &value);

/**
 * Whether a netlist keeps the rules of M-ELEC-1 and the limits above; the reason when it does not: a designator, pin or net name
 * used twice, a net naming a pin that no part has, a pin on two nets, or too much.
 */
std::optional<Refusal> check(const Netlist &netlist);

} // namespace core::electronics
