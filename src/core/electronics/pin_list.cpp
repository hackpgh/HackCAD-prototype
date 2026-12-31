/**
 * @file
 * From a line of text to two pins, with what was probably meant when a name is not known.
 */
#include "core/electronics/pin_list.h"

#include "core/electronics/boards.h"
#include "core/electronics/join_nets.h"
#include "core/electronics/loose_wires.h"
#include "core/electronics/pins.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

constexpr std::string_view SPACE = " \t\r";
constexpr std::size_t LONGEST_SHOWN = 60, MOST_WRONG_LETTERS = 2;

std::string_view trimmed(std::string_view text) {
    const auto first = text.find_first_not_of(SPACE);
    return first == std::string_view::npos ? std::string_view() : text.substr(first, text.find_last_not_of(SPACE) - first + 1);
}

std::string lower(std::string_view text) {
    std::string result(text);
    std::ranges::transform(result, result.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; });
    return result;
}

/** A piece of the text for a sentence: one line of moderate length, cut between two letters. */
std::string shown(std::string_view text) {
    std::string result(text.substr(0, LONGEST_SHOWN));
    if (text.size() > LONGEST_SHOWN) {
        for (std::size_t end = LONGEST_SHOWN; end > 0 && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80; --end)
            result.pop_back();
        result += "…";
    }
    std::ranges::replace_if(result, [](char c) { return static_cast<unsigned char>(c) < 0x20 || c == 0x7F; }, ' ');
    return result;
}

/** How many letters have to be changed, added or left out to make one name of the other. */
std::size_t wrong_letters(std::string_view a, std::string_view b) {
    std::vector<std::size_t> row(b.size() + 1);
    for (std::size_t j = 0; j < row.size(); ++j)
        row[j] = j;
    for (std::size_t i = 1; i <= a.size(); ++i) {
        std::size_t corner = row[0];
        row[0] = i;
        for (std::size_t j = 1; j <= b.size(); ++j)
            corner = std::exchange(row[j], std::min({row[j] + 1, row[j - 1] + 1, corner + (a[i - 1] == b[j - 1] ? 0U : 1U)}));
    }
    return row.back();
}

/** The known name that is nearest to one that is not known, when it is near enough to be meant. */
class Nearest {
public:
    explicit Nearest(std::string name) : m_name(std::move(name)), m_least(std::min(MOST_WRONG_LETTERS + 1, m_name.size())) {}

    void see(const std::string &known) {
        if (known.size() > m_name.size() + MOST_WRONG_LETTERS || m_name.size() > known.size() + MOST_WRONG_LETTERS)
            return;
        if (const auto wrong = wrong_letters(m_name, lower(known)); wrong < m_least) {
            m_least = wrong;
            m_found = known;
        }
    }
    bool found() const { return !m_found.empty(); }
    std::string question() const { return m_found.empty() ? std::string() : " Did you mean " + m_found + "?"; }

private:
    std::string m_name, m_found;
    std::size_t m_least;
};

/** Something that was found by its name, or why not. */
struct Found {
    std::string name, reason;
};

/** The parts of a circuit by the names that a list may use for them. */
class Names {
public:
    explicit Names(const PinBook &book) : m_book(book) {
        for (const auto &part : book.netlist().parts) {
            m_designators.emplace(lower(part.designator), part.designator);
            std::map<std::string, std::string> called;
            const auto call = [&](std::string_view name) {
                if (!trimmed(name).empty())
                    called.emplace(lower(trimmed(name)), trimmed(name));
            };
            call(part.value);
            if (const auto known = book.library(part)) {
                call(known->name);
                call(std::string_view(known->name).substr(0, known->name.find_first_of(" ,")));
            }
            for (const auto &[key, name] : called) {
                auto &[text, parts] = m_names[key];
                text = name;
                parts.push_back(part.designator);
            }
        }
    }

    /** The designator that a name stands for (C2). */
    std::optional<Found> part(std::string_view name) const {
        const auto key = lower(name);
        if (const auto known = m_designators.find(key); known != m_designators.end())
            return Found{known->second, {}};
        const auto known = m_names.find(key);
        if (known == m_names.end())
            return std::nullopt;
        const auto &parts = known->second.second;
        if (parts.size() == 1)
            return Found{parts.front(), {}};
        return Found{{}, "There are " + std::to_string(parts.size()) + " parts called " + shown(name) + ". Write " + parts[0] + " or " + parts[1] +
                             (parts.size() > 2 ? " or another one." : ".")};
    }

    Nearest near_part(std::string_view name) const {
        Nearest nearest(lower(name));
        for (const auto &[key, designator] : m_designators)
            nearest.see(designator);
        for (const auto &[key, known] : m_names)
            nearest.see(known.first);
        return nearest;
    }

    /** The number of a pin by its number, its name, or what a program calls it. */
    Found pin(const std::string &designator, std::string_view text) const {
        std::string wanted;
        for (const char c : lower(text))
            if (c != ' ')
                wanted += c;
        const auto &part = *part_named(m_book.netlist(), designator);
        if (constexpr std::string_view PIN = "pin"; wanted.starts_with(PIN))
            if (const auto *numbered = by_number(part, std::string_view(wanted).substr(PIN.size())))
                return {numbered->number, {}};
        const auto *numbered = by_number(part, wanted);
        std::vector<const Pin *> named;
        for (const auto &pin : part.pins)
            if (lower(pin.name) == wanted || is_code(designator, pin, wanted))
                named.push_back(&pin);
        if (numbered && (named.empty() || std::ranges::find(named, numbered) != named.end()))
            return {numbered->number, {}};
        // The grounds of a part are one, and so are the pins of one voltage.
        const bool same = !named.empty() && std::ranges::all_of(named, [&](const Pin *pin) {
            return pin == named[0] || (pin->role == named[0]->role && (pin->role == "ground" || pin->role == "supply"));
        });
        if (!numbered && same)
            return {named[0]->number, {}};
        if (!named.empty()) {
            const auto &one = numbered ? *numbered : *named[1];
            return {{}, shown(text) + " of " + designator + " can be " + both(one) + " or " + both(*named[0]) + ". Write which one."};
        }
        Nearest nearest(wanted);
        for (const auto &pin : part.pins) {
            nearest.see(pin.number);
            if (!pin.name.empty())
                nearest.see(pin.name);
        }
        return {{}, designator + " has no pin " + shown(text) + "." + nearest.question()};
    }

private:
    static const Pin *by_number(const Part &part, std::string_view wanted) {
        const auto found = std::ranges::find_if(part.pins, [&](const Pin &pin) { return lower(pin.number) == wanted; });
        return found == part.pins.end() ? nullptr : &*found;
    }

    /** `8`, `D8`, `IO8`, `GP8` and `GPIO8` are all the pin that a program calls 8. */
    bool is_code(const std::string &designator, const Pin &pin, std::string_view wanted) const {
        const auto code = lower(m_book.facts(designator + "." + pin.number).code);
        if (code.empty())
            return false;
        for (const std::string_view before : {"gpio", "io", "gp", "d"})
            if (wanted.starts_with(before) && wanted.substr(before.size()) == code)
                return true;
        return wanted == code;
    }

    /** `pin 4 (GP2)`: a pin by its number, with its name. */
    static std::string both(const Pin &pin) {
        return "pin " + pin.number + (pin.name.empty() || pin.name == pin.number ? "" : " (" + pin.name + ")");
    }

    const PinBook &m_book;
    std::map<std::string, std::string> m_designators;
    std::map<std::string, std::pair<std::string, std::vector<std::string>>> m_names; ///< With what is written on the part.
};

/** `U1 D9`, `U1.D9` or `ESP32 DevKitC V4 GPIO 4`: split wherever a part and its pin come out. */
Found end_of(const Names &names, std::string_view text) {
    if (text.empty())
        return {{}, "One side has no pin."};
    std::string no_pin, not_one, not_known;
    for (std::size_t at = text.find_first_of(" ."); at != std::string_view::npos; at = text.find_first_of(" .", at + 1)) {
        const auto name = trimmed(text.substr(0, at)), pin = trimmed(text.substr(at + 1));
        if (name.empty() || pin.empty())
            continue;
        const auto part = names.part(name);
        if (part && part->name.empty())
            not_one = part->reason;
        if (part && !part->name.empty()) {
            const auto number = names.pin(part->name, pin);
            if (!number.name.empty())
                return {part->name + "." + number.name, {}};
            if (no_pin.empty())
                no_pin = number.reason;
        }
        if (part)
            continue;
        if (const auto nearest = names.near_part(name); not_known.empty() || nearest.found())
            not_known = "No part called " + shown(name) + "." + nearest.question();
    }
    const auto &reason = !no_pin.empty() ? no_pin : !not_one.empty() ? not_one : not_known;
    return {{}, reason.empty() ? "“" + shown(text) + "” is not a part and its pin. Write both, such as U1 D9." : reason};
}

/** Where the first side of a line ends and the second one begins (C1). */
std::optional<std::pair<std::size_t, std::size_t>> separator(std::string_view line) {
    std::optional<std::pair<std::size_t, std::size_t>> first;
    const auto text = lower(line);
    for (const std::string_view one : {"\t", ",", "->", "→", " to "})
        if (const auto at = text.find(one); at != std::string::npos && (!first || at < first->first))
            first = {at, at + one.size()};
    return first;
}

/** What a net is for, by the pins on it. */
std::string role_of(const Netlist &netlist, const Net &net) {
    std::string role = net.role;
    for (const auto &pin : net.pins)
        for (const auto &one : part_named(netlist, designator_of(pin))->pins)
            if (one.number == number_of_pin(pin) && (one.role == "ground" || one.role == "supply"))
                role = one.role;
    return role;
}

/** Gives the net of a pin the name of the line; when another net has it, they are one net. */
std::string name_net(Model &model, const std::string &pin, const std::string &name) {
    auto netlist = *model.netlist;
    const auto &net = *net_of(netlist, pin);
    if (lower(net.name) == lower(name))
        return {};
    if (!net.name.empty())
        return "These pins are on the net " + net.name + " already, not on " + shown(name) + ".";
    const auto named = std::ranges::find_if(netlist.nets, [&](const Net &one) { return lower(one.name) == lower(name); });
    if (named == netlist.nets.end()) {
        auto &mine = *std::ranges::find(netlist.nets, net.id, &Net::id);
        mine.role = role_of(netlist, mine);
        mine.name = name;
    } else {
        const auto joined = join_nets(model, netlist, {.net = net.id, .pins = {}}, {.net = named->id, .pins = {}});
        if (const auto *refused = std::get_if<Refusal>(&joined))
            return refused->reason;
        merge_copper(model, std::get<OneNet>(joined).gone, std::get<OneNet>(joined).net);
    }
    auto kept = keep_netlist(Applied{std::move(model), ""}, std::move(netlist));
    if (const auto *refused = std::get_if<Refusal>(&kept))
        return refused->reason;
    model = std::move(std::get<Applied>(kept).model);
    return {};
}

/** Connects the pins of a line; the reason when that is refused. */
std::string connect_line(Model &model, const PinLine &line) {
    const auto *net = net_of(*model.netlist, line.from);
    if (line.from != line.to && net && net == net_of(*model.netlist, line.to))
        return "These pins are connected already.";
    const auto made = add_wire_between(model, line.from, line.to);
    if (const auto *refused = std::get_if<Refusal>(&made)) {
        const bool names = refused->reason.starts_with("net_name_conflict");
        return names ? "This would join two nets that have names, " + net->name + " and " + net_of(*model.netlist, line.to)->name + "." : refused->reason;
    }
    if (!line.net.empty())
        if (auto reason = name_net(model, line.from, line.net); !reason.empty())
            return reason;
    const auto refused = pins_refused(PinBook(model), line.from, line.to);
    return refused ? refused->reason : std::string();
}

/** Reads the names of a line. */
void read_line(const Names &names, std::string_view text, PinLine &line) {
    if (text.size() > LONGEST_LIST_LINE) {
        line.reason = "The line is too long. A line has " + std::to_string(LONGEST_LIST_LINE) + " letters at most.";
        return;
    }
    if (const auto colon = text.rfind(':'); colon != std::string_view::npos) {
        const auto net = trimmed(text.substr(colon + 1));
        text = trimmed(text.substr(0, colon));
        if (net.size() > LONGEST_NAME || std::ranges::any_of(net, [](char c) { return static_cast<unsigned char>(c) < 0x20 || c == 0x7F; })) {
            line.reason = "The name of a net has " + std::to_string(LONGEST_NAME) + " letters at most, on one line.";
            return;
        }
        line.net = net;
    }
    const auto between = separator(text);
    if (!between) {
        line.reason = "This is not a connection. Write two pins with -> between them, such as U1 D9 -> R1 1.";
        return;
    }
    const auto from = end_of(names, trimmed(text.substr(0, between->first))), to = end_of(names, trimmed(text.substr(between->second)));
    line.from = from.name;
    line.to = to.name;
    line.reason = !from.reason.empty() ? from.reason : to.reason;
}

std::string too_much(std::string_view text) {
    if (text.size() > MOST_LIST_BYTES)
        return "The text is too long. A pin list has " + std::to_string(MOST_LIST_BYTES / 1024) + " KB at most.";
    if (std::size_t(std::ranges::count(text, '\n')) + (text.ends_with('\n') ? 0 : 1) > MOST_LIST_LINES)
        return "The text has too many lines. A pin list has " + std::to_string(MOST_LIST_LINES) + " at most.";
    return {};
}

} // namespace

PinList read_pin_list(const Model &model, std::string_view text, const std::vector<std::size_t> &chosen, const std::function<bool()> &stop) {
    PinList result{.lines = {}, .problem = too_much(text), .model = model};
    if (!result.problem.empty())
        return result;
    if (!model.netlist || model.netlist->parts.empty()) {
        result.problem = "The project has no electronic parts yet. Add them first, then paste the list.";
        return result;
    }
    if (constexpr std::string_view MARK = "\xEF\xBB\xBF"; text.starts_with(MARK)) // some editors begin a file with it
        text.remove_prefix(MARK.size());
    const PinBook book(model);
    const Names names(book);
    const std::set<std::size_t> use(chosen.begin(), chosen.end());
    for (std::size_t number = 1; !text.empty() && !(stop && stop()); ++number) {
        const auto end = std::min(text.find('\n'), text.size());
        const auto one = trimmed(text.substr(0, end));
        text.remove_prefix(std::min(end + 1, text.size()));
        if (one.empty() || one.front() == '#' || (!use.empty() && !use.contains(number)))
            continue;
        PinLine line{.number = number, .text = shown(one), .from = {}, .to = {}, .net = {}, .reason = {}};
        read_line(names, one, line);
        if (line.reason.empty()) {
            auto tried = result.model;
            line.reason = connect_line(tried, line);
            if (line.reason.empty())
                result.model = std::move(tried);
        }
        result.lines.push_back(std::move(line));
    }
    if (result.lines.empty())
        result.problem = "The text has no connection. Write one in each line, such as U1 D9 -> R1 1.";
    return result;
}

} // namespace core::electronics
