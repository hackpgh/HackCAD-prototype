#include "core/library/electronic.h"

#include "core/electronics/schematic.h"
#include "core/json_fields.h"
#include "core/library/fields.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace library {
namespace {

using core::Refusal;
using fields::list_of;
using fields::text;
using fields::unknown_entry;
using kernel::Point2;
using Known = std::set<std::string, std::less<>>;

const Known ELECTRONIC = {"prefix", "pins", "ratings", "pads", "holes", "outline", "marks", "height", "travel", "ports", "edge", "warm", "leads", "offboard", "word", "symbol", "board", "rules", "bare", "picture"};
const Known LEADS = {"shortest", "longest"};
const Known PIN = {"number", "name", "role", "can", "called", "note", "reserved", "needs", "signal", "power"};
const Known WIRE_END = {"pin", "at"};
const Known PAD = {"pin", "at", "size", "shape", "hole"};
const Known BORE = {"at", "size"};
const Known PORT = {"name", "at", "direction", "width", "height", "up", "card"};
const Known BOARD = {"thickness", "underside", "version", "corners", "keepOut"};
const Known PICTURE = {"width", "height", "right", "up"};
const Known KEEP_OUT = {"name", "outline"};

/** No part is larger, in mm; a file that says so is broken. */
constexpr double LARGEST = 1000;

std::optional<Point2> point(const json::Value *value) {
    const auto two = fields::numbers<2>(value);
    if (!two || !(std::abs((*two)[0]) <= LARGEST) || !(std::abs((*two)[1]) <= LARGEST))
        return std::nullopt;
    return Point2{(*two)[0], (*two)[1]};
}

/** A length above 0. */
std::optional<double> length(const json::Value &object, std::string_view name) {
    const double found = json_fields::number_of(object, name, 0);
    return found > 0 && found <= LARGEST ? std::optional(found) : std::nullopt;
}

std::optional<std::vector<Point2>> points(const json::Value &list, std::size_t fewest) {
    const auto *items = list.as<json::Array>();
    if (!items || items->size() < fewest || items->size() > MOST_PADS)
        return std::nullopt;
    std::vector<Point2> result;
    for (const auto &item : *items) {
        const auto one = point(&item);
        if (!one)
            return std::nullopt;
        result.push_back(*one);
    }
    return result;
}

/** Does `take` for every object of a list, which knows only some entries; the first refusal ends it. */
std::optional<Refusal> each(const json::Value &of, std::string_view name, const Known &known,
                            const std::function<std::optional<Refusal>(const json::Value &)> &take) {
    const auto list = list_of(of, name, false);
    if (const auto *refusal = std::get_if<Refusal>(&list))
        return *refusal;
    const auto *items = std::get<const json::Array *>(list);
    if (!items)
        return std::nullopt;
    if (items->size() > MOST_PADS)
        return Refusal{"\"" + std::string(name) + "\" has more than " + std::to_string(MOST_PADS) + " entries."};
    for (const auto &item : *items) {
        if (!item.as<json::Object>())
            return Refusal{"An entry of \"" + std::string(name) + "\" is not an object."};
        if (auto refusal = unknown_entry(item, known, "\"" + std::string(name) + "\""))
            return refusal;
        if (auto refusal = take(item))
            return refusal;
    }
    return std::nullopt;
}

std::optional<Refusal> take_pad(const json::Value &item, Electronic &part) {
    const auto at = point(item.member("at")), size = point(item.member("size"));
    const auto hole = item.member("hole") ? point(item.member("hole")) : Point2{};
    if (!at || !size || !hole || size->x <= 0 || size->y <= 0)
        return Refusal{"A pad needs \"at\" and \"size\", two numbers each, the size larger than 0."};
    Pad pad{text(item, "pin"), *at, size->x, size->y, text(item, "shape"), hole->x, hole->y};
    if (pad.shape != "round" && pad.shape != "oval" && pad.shape != "rect")
        return Refusal{"The \"shape\" of a pad is round, oval or rect."};
    if (pad.shape == "round" && pad.width != pad.height)
        return Refusal{"A round pad is as wide as high."};
    if (item.member("hole") && !(hole->x > 0 && hole->y > 0 && hole->x < size->x && hole->y < size->y))
        return Refusal{"The \"hole\" of a pad is two numbers larger than 0 and smaller than its size."};
    if (std::ranges::none_of(part.pins, [&](const auto &pin) { return pin.number == pad.pin; }))
        return Refusal{"A pad names the pin \"" + pad.pin + "\", which the part does not have."};
    part.pads.push_back(std::move(pad));
    return std::nullopt;
}

std::optional<Refusal> take_port(const json::Value &item, Electronic &part) {
    const auto at = point(item.member("at")), way = point(item.member("direction"));
    const auto width = length(item, "width"), height = length(item, "height");
    const double reach = way ? std::hypot(way->x, way->y) : 0;
    if (text(item, "name").empty() || !at || !width || !height || reach <= 0)
        return Refusal{"A port needs \"name\", \"at\" and \"direction\", two numbers each, \"width\" and \"height\"."};
    const auto up = item.member("up") ? length(item, "up") : std::nullopt;
    if (item.member("up") && !up)
        return Refusal{"The \"up\" of a port is the height of its middle in mm, larger than 0, or it is left out."};
    const auto *card = item.member("card");
    if (card && !card->as<bool>())
        return Refusal{"The \"card\" of a port says with true or false whether a card goes into it."};
    part.ports.push_back({text(item, "name"), *at, {way->x / reach, way->y / reach}, *width, *height, up, card && *card->as<bool>()});
    return std::nullopt;
}

bool is_ability(const std::string &word) { return std::ranges::find(ABILITIES, word) != ABILITIES.end(); }

/** A word that can be part of a name in a program: capitals, digits and `_`, a letter first. */
bool is_code_word(const std::string &word) {
    const auto fits = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; };
    return word.size() <= 24 && std::ranges::all_of(word, fits) && (word.empty() || (word[0] >= 'A' && word[0] <= 'Z'));
}

/** What a pin says of itself beyond number, name and role (R-ELEC-032 C1). */
std::optional<Refusal> take_facts(const json::Value &item, Electronic &part) {
    PinFacts facts{.can = {}, .code = text(item, "called"), .note = text(item, "note"), .reserved = text(item, "reserved"), .needs = text(item, "needs"), .signal = text(item, "signal"), .power = text(item, "power")};
    const auto which = "The pin \"" + text(item, "number") + "\"";
    if (const auto *can = item.member("can")) {
        const auto *list = can->as<json::Array>();
        if (!list || list->size() > ABILITIES.size())
            return Refusal{which + " has a \"can\" that is not a short list."};
        for (const auto &one : *list) {
            const auto *word = one.as<std::string>();
            if (!word || !is_ability(*word) || facts.can_do(*word))
                return Refusal{which + " has a \"can\" that HackCAD does not know, or one twice."};
            facts.can.push_back(*word);
        }
    }
    if (!facts.needs.empty() && !is_ability(facts.needs))
        return Refusal{which + " has a \"needs\" that HackCAD does not know: " + facts.needs};
    const auto fits = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'); };
    if (facts.code.size() > 4 || !std::ranges::all_of(facts.code, fits) || (facts.code.empty() && !facts.can.empty()))
        return Refusal{which + " of a controller needs a \"called\" of 1 to 4 digits or capitals, such as 8 or A6."};
    if (!is_code_word(facts.signal))
        return Refusal{which + " has a \"signal\" that is no word of capitals and digits: " + facts.signal};
    if (!facts.power.empty() && std::ranges::find(POWERS, facts.power) == POWERS.end())
        return Refusal{which + " has a \"power\" that HackCAD does not know: " + facts.power};
    part.facts.push_back(std::move(facts));
    return std::nullopt;
}

/** Where the wires of a part begin that is not mounted on a board. */
std::optional<Refusal> take_wire_end(const json::Value &item, Electronic &part) {
    const auto at = fields::numbers<3>(item.member("at"));
    const auto number = text(item, "pin");
    if (!at || std::ranges::any_of(*at, [](double one) { return !(std::abs(one) <= LARGEST); }))
        return Refusal{"An entry of \"offboard\" needs \"at\", three numbers."};
    if (std::ranges::none_of(part.pins, [&](const auto &pin) { return pin.number == number; }) || std::ranges::any_of(part.offboard, [&](const auto &one) { return one.pin == number; }))
        return Refusal{"\"offboard\" names the pin \"" + number + "\", which the part does not have, or twice."};
    part.offboard.push_back({number, {(*at)[0], (*at)[1], (*at)[2]}});
    return std::nullopt;
}

/** The pins, each with a number of its own (R-ELEC-008 C4). */
std::optional<Refusal> read_pins(const json::Value &value, Electronic &part) {
    if (auto refusal = each(value, "pins", PIN, [&](const json::Value &item) { return take_facts(item, part); }))
        return refusal;
    part.pins = core::electronics::pins_of(value.member("pins"));
    std::set<std::string> numbers;
    for (const auto &pin : part.pins) {
        if (auto problem = core::electronics::pin_problem(pin.number))
            return Refusal{"A pin cannot be used: " + *problem};
        if (!numbers.insert(pin.number).second)
            return Refusal{"Two pins have the number \"" + pin.number + "\"."};
    }
    if (part.pins.empty() && !part.bare)
        return Refusal{"An electronic part needs \"pins\"."};
    return std::nullopt;
}

std::optional<Refusal> read_shape(const json::Value &value, Electronic &part) {
    const auto *outline = value.member("outline");
    const auto corners = outline ? points(*outline, 3) : std::nullopt;
    if (!corners)
        return Refusal{"An electronic part needs an \"outline\" of at least three points, two numbers each."};
    part.outline = *corners;
    const auto marks = list_of(value, "marks", false);
    if (const auto *refusal = std::get_if<Refusal>(&marks))
        return *refusal;
    if (const auto *list = std::get<const json::Array *>(marks))
        for (const auto &line : *list) {
            const auto along = points(line, 2);
            if (!along || part.marks.size() >= MOST_PADS)
                return Refusal{"Each of the \"marks\" is a line of at least two points, two numbers each."};
            part.marks.push_back(*along);
        }
    if (value.member("height")) {
        part.height = length(value, "height");
        if (!part.height)
            return Refusal{"The \"height\" of an electronic part is a number in mm larger than 0, or it is left out."};
    }
    if (value.member("travel")) {
        part.travel = length(value, "travel");
        if (!part.travel || !part.height)
            return Refusal{"The \"travel\" of an electronic part is a number in mm larger than 0, and it needs the \"height\" of the button."};
    }
    return std::nullopt;
}

/** What a finished board says of itself: how it can be held, and what has to stay free (R-LIB-017 C2). */
std::optional<Refusal> read_board(const json::Value &value, Electronic &part) {
    const auto *told = value.member("board");
    if (!told)
        return std::nullopt;
    if (!told->as<json::Object>())
        return Refusal{"The \"board\" of an electronic part is not an object."};
    if (auto unknown = unknown_entry(*told, BOARD, "\"board\""))
        return unknown;
    ModuleBoard board;
    const auto thickness = length(*told, "thickness");
    board.underside = json_fields::number_of(*told, "underside", 0);
    board.version = text(*told, "version");
    if (!thickness || !(board.underside >= 0 && board.underside <= LARGEST))
        return Refusal{"The \"board\" of an electronic part needs a \"thickness\" larger than 0, and an \"underside\" that is not below 0."};
    board.thickness = *thickness;
    if (const auto *corners = told->member("corners")) {
        const auto four = points(*corners, 4);
        if (!four || four->size() != 4)
            return Refusal{"The \"corners\" of a \"board\" are four points, two numbers each."};
        board.corners = *four;
    }
    const auto take_zone = [&](const json::Value &item) -> std::optional<Refusal> {
        const auto *outline = item.member("outline");
        const auto around = outline ? points(*outline, 3) : std::nullopt;
        if (text(item, "name").empty() || !around)
            return Refusal{"An entry of \"keepOut\" needs a \"name\" and an \"outline\" of at least three points."};
        board.keep_out.push_back({text(item, "name"), *around});
        return std::nullopt;
    };
    if (auto refusal = each(*told, "keepOut", KEEP_OUT, take_zone))
        return refusal;
    part.board = std::move(board);
    return std::nullopt;
}

/** The rectangle around the outline of a part: its middle, width and height. */
std::pair<Point2, Point2> around(const std::vector<Point2> &outline) {
    const auto [left, right] = std::ranges::minmax(outline, {}, &Point2::x);
    const auto [low, high] = std::ranges::minmax(outline, {}, &Point2::y);
    return {{(left.x + right.x) / 2, (low.y + high.y) / 2}, {right.x - left.x, high.y - low.y}};
}

/** Where the picture of a display is (R-ELEC-038 C1). */
std::optional<Refusal> read_picture(const json::Value &value, Electronic &part) {
    const auto *told = value.member("picture");
    if (!told)
        return std::nullopt;
    const auto width = length(*told, "width"), height = length(*told, "height");
    if (unknown_entry(*told, PICTURE, "\"picture\"") || !width || !height || part.outline.empty())
        return Refusal{"The \"picture\" of an electronic part with an outline has a \"width\" and a \"height\" larger than 0, and \"right\" and \"up\" from the middle of the part."};
    part.picture = Picture{*width, *height, json_fields::number_of(*told, "right", 0), json_fields::number_of(*told, "up", 0)};
    const auto size = around(part.outline).second;
    if (!off_the_display(*part.picture, size.x, size.y).empty())
        return Refusal{"The \"picture\" of an electronic part lies within its outline."};
    return std::nullopt;
}

/** Which rules of the design check hold for the part (R-ELEC-035 C1, R-ELEC-036 C1). */
std::optional<Refusal> read_rules(const json::Value &value, Electronic &part) {
    const auto list = list_of(value, "rules", false);
    if (const auto *refusal = std::get_if<Refusal>(&list))
        return *refusal;
    const auto *words = std::get<const json::Array *>(list);
    if (!words)
        return std::nullopt;
    for (const auto &one : *words) {
        const auto *word = one.as<std::string>();
        if (!word || std::ranges::find(RULES, *word) == RULES.end() || part.has_rule(*word))
            return Refusal{"The \"rules\" of an electronic part have a word that HackCAD does not know, or one twice."};
        part.rules.push_back(*word);
    }
    const bool contact = std::ranges::count(part.facts, "contact", &PinFacts::power) >= 2;
    if (part.has_rule(BREAKS_MOTOR_POWER) && !contact)
        return Refusal{"A part that breaks the power of motors needs two pins whose \"power\" is contact."};
    return std::nullopt;
}

} // namespace

const PinFacts *Electronic::facts_of(std::string_view number) const {
    const auto found = std::ranges::find(pins, number, &core::electronics::Pin::number);
    const auto at = static_cast<std::size_t>(found - pins.begin());
    return at < facts.size() ? &facts[at] : nullptr;
}

Point2 Electronic::picture_middle() const {
    const auto middle = around(outline).first;
    return {middle.x + picture->right, middle.y + picture->up};
}

bool Electronic::is_controller() const {
    return std::ranges::any_of(facts, [](const PinFacts &one) { return !one.can.empty(); });
}

std::string off_the_display(const Picture &picture, double width, double height) {
    constexpr double SAME = 1e-6;
    const auto over = [&](double beyond, const char *edge) {
        return beyond > SAME ? "These numbers put the picture " + stock::decimals(std::round(beyond * 100) / 100) + " mm past the " + edge + " edge." : std::string();
    };
    for (const auto &text : {over(picture.right + picture.width / 2 - width / 2, "right"), over(picture.width / 2 - picture.right - width / 2, "left"),
                             over(picture.up + picture.height / 2 - height / 2, "top"), over(picture.height / 2 - picture.up - height / 2, "bottom")})
        if (!text.empty())
            return text;
    return {};
}

std::variant<Electronic, Refusal> read_electronic(const json::Value &value) {
    if (!value.as<json::Object>())
        return Refusal{"\"electronic\" is not an object."};
    if (auto unknown = unknown_entry(value, ELECTRONIC, "\"electronic\""))
        return *unknown;
    Electronic part;
    part.prefix = text(value, "prefix");
    if (auto problem = core::electronics::prefix_problem(part.prefix))
        return Refusal{"The \"prefix\" of an electronic part cannot be used: " + *problem};
    part.ratings = core::electronics::ratings_of(value.member("ratings"));
    part.at_edge = json_fields::yes(value, "edge", false);
    part.warm = json_fields::yes(value, "warm", false);
    part.bare = json_fields::yes(value, "bare", false);
    if (auto refusal = read_pins(value, part))
        return *refusal;
    if (auto refusal = each(value, "pads", PAD, [&](const json::Value &item) { return take_pad(item, part); }))
        return *refusal;
    if (auto refusal = each(value, "offboard", WIRE_END, [&](const json::Value &item) { return take_wire_end(item, part); }))
        return *refusal;
    if (!part.offboard.empty() && !part.pads.empty())
        return Refusal{"An electronic part has \"pads\" or \"offboard\", not both."};
    for (const auto &pin : part.pins)
        if (std::ranges::none_of(part.pads, [&](const Pad &pad) { return pad.pin == pin.number; }) &&
            std::ranges::none_of(part.offboard, [&](const WireEnd &end) { return end.pin == pin.number; }))
            return Refusal{"The pin \"" + pin.number + "\" has no pad."};
    part.word = text(value, "word");
    if (!is_code_word(part.word))
        return Refusal{"The \"word\" of an electronic part is of capitals and digits: " + part.word};
    part.symbol = text(value, "symbol");
    if (!part.symbol.empty() && !core::electronics::schematic::is_symbol(part.symbol))
        return Refusal{"The \"symbol\" of an electronic part is none that HackCAD draws: " + part.symbol};
    const auto take_bore = [&](const json::Value &item) -> std::optional<Refusal> {
        const auto at = point(item.member("at"));
        const auto size = length(item, "size");
        if (!at || !size)
            return Refusal{"A hole of an electronic part needs \"at\", two numbers, and a \"size\" larger than 0."};
        part.holes.push_back({*at, *size});
        return std::nullopt;
    };
    if (auto refusal = each(value, "holes", BORE, take_bore))
        return *refusal;
    if (auto refusal = each(value, "ports", PORT, [&](const json::Value &item) { return take_port(item, part); }))
        return *refusal;
    if (auto refusal = read_rules(value, part))
        return *refusal;
    if (auto refusal = read_board(value, part))
        return *refusal;
    if (auto refusal = part.offboard.empty() || part.board ? read_shape(value, part) : std::nullopt)
        return *refusal;
    if (auto refusal = read_picture(value, part))
        return *refusal;
    if (part.at_edge && part.ports.empty())
        return Refusal{"A connector that belongs on an edge needs a port."};
    if (const auto *leads = value.member("leads")) {
        const auto shortest = length(*leads, "shortest"), longest = length(*leads, "longest");
        if (unknown_entry(*leads, LEADS, "\"leads\"") || !shortest || !longest || *shortest > *longest || part.pads.size() != 2)
            return Refusal{"The \"leads\" of an electronic part with two pads are the \"shortest\" and \"longest\" way between its holes, in mm."};
        part.leads = Leads{*shortest, *longest};
    }
    return part;
}

} // namespace library
