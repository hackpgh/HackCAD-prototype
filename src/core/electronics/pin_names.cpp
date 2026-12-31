/**
 * @file
 * From the circuit to the names in a program.
 */
#include "core/electronics/pin_names.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

/**
 * Names in capitals that Arduino.h, the board files of Arduino or the C library may define as macros or constants. A name of one letter
 * and digits (`A0`, `D1`, `B101`, `T3`) is taken to be one too.
 */
constexpr std::array<std::string_view, 58> TAKEN = {
    "ABS",    "ANALOG", "APB",    "ARDUINO", "BIN",      "BIT",      "BUTTON_BUILTIN", "BUFSIZ", "CHANGE",      "DEC",    "DEFAULT", "DISABLED", "DISPLAY",
    "EOF",    "ERANGE", "EDOM",   "ERR",     "EXTERNAL", "FALLING",  "FALSE",          "FPSTR",  "HALF_PI",     "HEX",    "HIGH",    "INFINITY", "INPUT",
    "INPUT_PULLDOWN",   "INPUT_PULLUP",      "INTERNAL", "LED_BUILTIN", "LOW",         "LSBFIRST", "MISO",      "MOSI",   "MSBFIRST", "NAN",     "NOT_A_PIN",
    "NULL",   "OCT",    "OUTPUT", "OUTPUT_OPEN_DRAIN",   "PI",       "PIN",            "PROGMEM", "PULLDOWN",   "PULLUP", "RISING",  "RX",       "SCK",
    "SCL",    "SDA",    "SERIAL", "SS",      "TRUE",     "TWO_PI",   "TX",             "EULER",   "RGB_BUILTIN"};

bool is_letter(char c) { return c >= 'A' && c <= 'Z'; }
bool is_digit(char c) { return c >= '0' && c <= '9'; }

bool taken(std::string_view name) {
    return name.size() == 1 || std::ranges::find(TAKEN, name) != TAKEN.end() || name.starts_with("HACKCAD_") ||
           std::ranges::all_of(name.substr(1), is_digit);
}

/** Capitals, digits and single `_` between them. */
std::string plain(std::string_view text) {
    std::string name;
    for (const char one : text) {
        const char c = one >= 'a' && one <= 'z' ? static_cast<char>(one - 'a' + 'A') : one;
        if (is_letter(c) || is_digit(c))
            name += c;
        else if (!name.empty() && name.back() != '_')
            name += '_';
    }
    while (!name.empty() && name.back() == '_')
        name.pop_back();
    return name;
}

std::string shortened(std::string name) {
    if (name.size() > LONGEST_NAME)
        name.resize(LONGEST_NAME);
    while (!name.empty() && name.back() == '_')
        name.pop_back();
    return name;
}

/** The pin whose signal a pin of a controller carries: one that wants something, else the first of another part. */
std::string carried(const PinBook &book, const std::string &pin) {
    const auto *net = net_of(book.netlist(), pin);
    if (!net || book.is_power(*net))
        return {};
    if (const auto wants = book.wants_on(*net); !wants.empty())
        return wants.front().pin;
    const auto other = std::ranges::find_if(net->pins, [&](const std::string &one) { return designator_of(one) != designator_of(pin); });
    return other == net->pins.end() ? std::string() : *other;
}

/** A pin in use and the one that it carries the signal of. */
struct Use {
    std::string pin, carries;
};

/** The names that the parts give: `LED_PIN`, or `LED2_PIN` for the second of several with one word. */
class Words {
public:
    Words(const PinBook &book, const std::vector<Use> &uses) : m_book(book) {
        for (const auto &part : book.netlist().parts)
            if (std::ranges::any_of(uses, [&](const Use &use) { return designator_of(use.carries) == part.designator; }))
                m_parts.push_back(&part);
    }

    std::string of(const std::string &pin) const {
        const auto &part = **std::ranges::find(m_parts, designator_of(pin), &Part::designator);
        const auto facts = m_book.facts(pin);
        const auto known = std::ranges::find(part.pins, number_of_pin(pin), &Pin::number);
        const auto signal = plain(facts.signal);
        if (const auto value = plain(part.value); word(part) == "BTN" && !value.empty())
            return code_name("BTN_" + value);
        const auto name = !signal.empty() ? signal : !plain(known->name).empty() ? plain(known->name) : plain(known->number);
        return code_name(numbered(part) + "_" + name);
    }

private:
    std::string word(const Part &part) const {
        const auto known = m_book.library(part);
        return known ? plain(known->electronic->word) : std::string();
    }
    std::string numbered(const Part &part) const {
        const auto own = word(part);
        if (own.empty())
            return part.designator;
        std::size_t before = 0, all = 0;
        for (const auto *one : m_parts)
            if (word(*one) == own) {
                ++all;
                before += one == &part ? all : 0;
            }
        return all > 1 ? own + std::to_string(before) : own;
    }

    const PinBook &m_book;
    std::vector<const Part *> m_parts;
};

/** A text for a comment of C: one line that cannot end the comment. */
std::string comment(const std::string &text) {
    std::string safe;
    for (const char c : text) {
        const bool control = static_cast<unsigned char>(c) < 0x20 || c == 0x7f;
        if ((c == '/' && !safe.empty() && safe.back() == '*') || (c == '*' && !safe.empty() && safe.back() == '/'))
            safe += ' ';
        safe += control ? ' ' : c;
    }
    return safe;
}

} // namespace

std::string code_name(std::string_view text) {
    auto name = plain(text);
    if (name.empty())
        return name;
    if (is_digit(name.front()) || taken(name))
        name.insert(0, "PIN_");
    return shortened(std::move(name));
}

std::vector<PinName> pin_names(const PinBook &book, const Part &controller) {
    std::vector<Use> uses;
    for (const auto &one : controller.pins) {
        const auto pin = controller.designator + "." + one.number;
        if (!book.programmed(pin))
            continue;
        if (auto carries = carried(book, pin); !carries.empty())
            uses.push_back({pin, std::move(carries)});
    }
    const Words words(book, uses);
    std::vector<PinName> names;
    std::set<std::string, std::less<>> made;
    for (const auto &use : uses) {
        const auto first = words.of(use.carries);
        auto name = first;
        for (std::size_t i = 2; !made.insert(name).second; ++i)
            name = shortened(first.substr(0, LONGEST_NAME - 6)) + "_" + std::to_string(i);
        const auto typed = std::ranges::find(book.netlist().names, use.pin, &CodeName::pin);
        const bool given = typed != book.netlist().names.end();
        names.push_back({.pin = use.pin, .code = book.facts(use.pin).code, .name = given ? typed->name : name, .typed = given});
    }
    for (auto &one : names)
        one.clash = std::ranges::count(names, one.name, &PinName::name) > 1;
    return names;
}

std::optional<std::string> header_problem(const PinBook &book, const Part &controller, const std::vector<PinName> &names) {
    if (names.empty())
        return "Nothing is connected to a pin of " + book.said_part(controller.designator) + " that a program can use.";
    const auto one = std::ranges::find(names, true, &PinName::clash);
    if (one == names.end())
        return std::nullopt;
    const auto other = std::find_if(one + 1, names.end(), [&](const PinName &next) { return next.name == one->name; });
    return book.label(one->pin) + " and " + book.label(other->pin) + " have the same name, " + one->name + ". Change one of them.";
}

std::variant<std::string, Refusal> pin_header(const PinBook &book, const Part &controller, const std::string &project) {
    auto names = pin_names(book, controller);
    if (auto problem = header_problem(book, controller, names))
        return Refusal{*std::move(problem)};
    std::ranges::sort(names, {}, &PinName::name);
    const auto known = plain(project);
    const auto guard = "HACKCAD_" + (known.empty() ? std::string() : known + "_") + "PINS_H";
    std::string text = "/* Pins of " + comment(project.empty() ? std::string("a project without a name") : project) + ": " +
                       comment(book.said_part(controller.designator)) + ". Made by HackCAD from the pin map. */\n#ifndef " + guard + "\n#define " + guard + "\n\n";
    for (const auto &one : names)
        text += "#define " + one.name + " " + one.code + "\n";
    return text + "\n#endif\n";
}

std::string header_file(const std::string &project) {
    std::string name;
    for (const char c : project)
        if (const char upper = c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c; is_letter(upper) || is_digit(c) || c == '-')
            name += c;
        else if (!name.empty() && name.back() != '_')
            name += '_';
    while (!name.empty() && name.back() == '_')
        name.pop_back();
    return name.empty() ? "pins.h" : name.substr(0, LONGEST_NAME) + "_pins.h";
}

} // namespace core::electronics
