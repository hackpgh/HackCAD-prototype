#include "core/electronics/schematic_symbols.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::electronics::schematic {
namespace {

constexpr int CELL = 6, LEAST_CELLS = 5, BARS = 9;
constexpr int UPRIGHT_ROOM = 40; ///< Beside a pin that points up or down.

constexpr std::array<std::string_view, 7> SYMBOLS = {"resistor", "potentiometer", "photoresistor", "led", "button", "switch", "motor"};

/** A pin in the drawing of a symbol: which of the part's, and where. */
struct Lead {
    std::size_t pin = 0;
    At at;
    Way way = Way::right;
};

/** A symbol as it is drawn unturned. */
struct Plan {
    std::vector<Lead> leads;
    std::vector<Stroke> strokes;
    std::vector<Stroke> wires; ///< The leads, which are no part of the body.
    std::vector<Text> marks;
    bool numbers = false;      ///< Whether it takes the numbers to tell its pins apart.
};

Stroke area(std::vector<At> points) { return {.kind = Stroke::Kind::area, .points = std::move(points), .radius = 0, .dashed = false}; }
Stroke circle(At middle, int radius) { return {.kind = Stroke::Kind::circle, .points = {middle}, .radius = radius, .dashed = false}; }

const std::vector<At> ZIGZAG = {{-18, 0}, {-15, -6}, {-9, 6}, {-3, -6}, {3, 6}, {9, -6}, {15, 6}, {18, 0}};
const std::vector<At> RECTANGLE = {{-18, -7}, {18, -7}, {18, 7}, {-18, 7}, {-18, -7}};

/** Two arrows side by side that go down to the right. */
void add_arrows(std::vector<Stroke> &strokes, At tip) {
    for (const int aside : {0, 9}) {
        const At at{tip.x + aside, tip.y};
        strokes.push_back(line({{at.x - 12, at.y - 12}, {at.x - 4, at.y - 4}}));
        strokes.push_back(area({at, {at.x - 7, at.y - 3}, {at.x - 3, at.y - 7}}));
    }
}

/** The number of the only pin that a word names, by its role or its name. */
std::optional<std::size_t> pin_called(const Part &part, std::string_view word) {
    std::optional<std::size_t> found;
    for (std::size_t i = 0; i < part.pins.size(); ++i)
        if (part.pins[i].role == word || part.pins[i].name == word) {
            if (found)
                return std::nullopt;
            found = i;
        }
    return found;
}

std::vector<std::size_t> pins_called(const Part &part, std::string_view word) {
    std::vector<std::size_t> found;
    for (std::size_t i = 0; i < part.pins.size(); ++i)
        if (part.pins[i].name == word)
            found.push_back(i);
    return found;
}

/** Two leads left and right, from the ends of the drawing outward. */
void add_leads(Plan &plan, std::size_t left, std::size_t right, int from, int out) {
    plan.leads = {{left, {-out, 0}, Way::left}, {right, {out, 0}, Way::right}};
    plan.wires = {line({{-out, 0}, {-from, 0}}), line({{from, 0}, {out, 0}})};
}

std::optional<Plan> led(const Part &part, bool iec) {
    const auto anode = pin_called(part, "anode"), cathode = pin_called(part, "cathode");
    if (part.pins.size() != 2 || !anode || !cathode)
        return std::nullopt;
    Plan plan;
    add_leads(plan, *anode, *cathode, 14, 30);
    if (iec)
        plan.strokes = {line({{-14, 0}, {14, 0}}), line({{-6, -7}, {-6, 7}, {6, 0}, {-6, -7}}), line({{6, -7}, {6, 7}})};
    else
        plan.strokes = {circle({0, 0}, 14), line({{-14, 0}, {-6, 0}}), area({{-6, -7}, {-6, 7}, {6, 0}}), line({{6, -7}, {6, 7}}), line({{6, 0}, {14, 0}})};
    for (const int aside : {0, 9}) {
        plan.strokes.push_back(line({{8 + aside, -15}, {16 + aside, -23}}));
        plan.strokes.push_back(area({{20 + aside, -27}, {17 + aside, -20}, {13 + aside, -24}}));
    }
    return plan;
}

std::optional<Plan> potentiometer(const Part &part, bool iec) {
    const auto wiper = pin_called(part, "wiper"), housing = pin_called(part, "mounting");
    const auto ends = pins_called(part, "end");
    if (!wiper || ends.size() != 2 || part.pins.size() != (housing ? 4u : 3u))
        return std::nullopt;
    Plan plan;
    add_leads(plan, ends[0], ends[1], 18, 40);
    plan.leads.push_back({*wiper, {0, -40}, Way::up});
    plan.wires.push_back(line({{0, -40}, {0, -20}}));
    const int tip = iec ? -8 : -1;
    plan.strokes = {line(iec ? RECTANGLE : ZIGZAG), line({{0, -20}, {0, tip - 9}}), area({{0, tip}, {-4, tip - 9}, {4, tip - 9}})};
    if (housing) {
        plan.strokes.push_back(line({{-24, -14}, {24, -14}, {24, 28}, {-24, 28}, {-24, -14}}, true));
        plan.leads.push_back({*housing, {-40, 20}, Way::left});
        plan.wires.push_back(line({{-40, 20}, {-24, 20}}));
    }
    plan.numbers = true;
    return plan;
}

std::optional<Plan> toggle(const Part &part, bool iec) {
    const auto common = pin_called(part, "common");
    const auto throws = pins_called(part, "throw");
    if (!common || throws.size() != 2 || part.pins.size() != 3)
        return std::nullopt;
    Plan plan;
    plan.leads = {{*common, {-30, 0}, Way::left}, {throws[0], {30, -10}, Way::right}, {throws[1], {30, 10}, Way::right}};
    plan.wires = {line({{-30, 0}, {-12, 0}}), line({{12, -10}, {30, -10}}), line({{12, 10}, {30, 10}})};
    if (iec) // the blade rests on the hook of the one contact and is away from that of the other
        plan.strokes = {line({{-12, 0}, {8, -6}}), line({{12, -10}, {4, -10}, {4, -3}}), line({{12, 10}, {4, 10}, {4, 3}})};
    else
        plan.strokes = {line({{-12, 0}, {8, -6}}), circle({-12, 0}, 2), circle({10, -10}, 2), circle({10, 10}, 2)};
    plan.numbers = true;
    return plan;
}

/** The plan of a symbol for a part, when the pins of the part are those the symbol has. */
std::optional<Plan> plan_of(const Part &part, std::string_view symbol, bool iec) {
    if (symbol == "led")
        return led(part, iec);
    if (symbol == "potentiometer")
        return potentiometer(part, iec);
    if (symbol == "switch")
        return toggle(part, iec);
    if (part.pins.size() != 2)
        return std::nullopt;
    Plan plan;
    if (symbol == "resistor" || symbol == "photoresistor") {
        add_leads(plan, 0, 1, 18, 30);
        plan.strokes = {line(iec ? RECTANGLE : ZIGZAG)};
        if (symbol == "photoresistor")
            add_arrows(plan.strokes, {-6, -10});
        return plan;
    }
    if (symbol == "button") {
        add_leads(plan, 0, 1, 15, 30);
        if (iec) // open at rest: the blade is away from the one side
            plan.strokes = {line({{-15, 0}, {-12, 0}}), line({{15, 0}, {12, 0}, {-12, -8}}), line({{0, -4}, {0, -16}}, true), line({{-5, -13}, {-5, -16}, {5, -16}, {5, -13}})};
        else
            plan.strokes = {circle({-12, 0}, 3), circle({12, 0}, 3), line({{-15, -8}, {15, -8}}), line({{0, -8}, {0, -18}})};
        return plan;
    }
    if (symbol == "motor") {
        add_leads(plan, 0, 1, 16, 30);
        plan.strokes = {circle({0, 0}, 16)};
        plan.marks = {{"M", {-6, -8, 6, 8}, "mark"}};
        plan.numbers = true;
        return plan;
    }
    return std::nullopt;
}

At turned(At at, int quarters) {
    for (int i = 0; i < quarters; ++i)
        at = {-at.y, at.x};
    return at;
}

/** Outward to the grid. */
Box on_grid(const Box &box) { return {-up_to_step(-box.left), -up_to_step(-box.top), up_to_step(box.right), up_to_step(box.bottom)}; }

/** Whether a pin to the side has the room over or under it for the sign of its net. */
bool has_room(const Shape &shape, const DrawnPin &pin, std::string_view role) {
    return is_level(pin.way) && std::ranges::none_of(shape.pins, [&](const DrawnPin &other) { return other.way == pin.way && (role == "ground" ? other.at.y > pin.at.y : other.at.y < pin.at.y); });
}

/** A symbol in one of its turns. It takes the room of both styles, so that nothing moves when the other is chosen. */
Shape shape_of(const Part &part, const std::string &symbol, const Plan &plan, const Plan &other, int turn, const std::vector<PinNet> &nets) {
    Shape shape{.symbol = symbol, .at = {}, .turn = turn, .body = {}, .area = {}, .pins = std::vector<DrawnPin>(part.pins.size()), .strokes = {}, .texts = {}};
    for (const auto &lead : plan.leads)
        shape.pins[lead.pin] = pin_at(part.pins[lead.pin], turned(lead.at, turn), Way((int(lead.way) + turn) % 4));
    shape.strokes = plan.strokes;
    const auto body_strokes = shape.strokes.size();
    shape.strokes.insert(shape.strokes.end(), plan.wires.begin(), plan.wires.end());
    for (auto &stroke : shape.strokes)
        for (auto &point : stroke.points)
            point = turned(point, turn);
    shape.body = box_of({shape.strokes.begin(), shape.strokes.begin() + std::ptrdiff_t(body_strokes)});
    auto others = other.strokes;
    for (auto &stroke : others)
        for (auto &point : stroke.points)
            point = turned(point, turn);
    shape.body = around(shape.body, box_of(others));
    for (std::size_t i = 0; i < nets.size(); ++i)
        shape.pins[i].bent = (nets[i].role == "ground" || nets[i].role == "supply") && has_room(shape, shape.pins[i], nets[i].role);
    shape.texts = plan.marks; // in the middle, where a turn leaves them
    if (plan.numbers)
        for (const auto &pin : shape.pins)
            shape.texts.push_back(number_text(pin));
    finish(shape, part, nets);
    return shape;
}

} // namespace

bool is_symbol(std::string_view name) { return std::ranges::find(SYMBOLS, name) != SYMBOLS.end(); }

Stroke line(std::vector<At> points, bool dashed) { return {.kind = Stroke::Kind::line, .points = std::move(points), .radius = 0, .dashed = dashed}; }

bool is_level(Way way) { return way == Way::left || way == Way::right; }

DrawnPin pin_at(const Pin &pin, At at, Way way) { return {.number = pin.number, .name = pin.name, .at = at, .way = way, .net = {}, .group = {}}; }

Text number_text(const DrawnPin &pin) {
    const int wide = cells(pin.number) * NUMBER_WIDTH;
    const auto [x, y] = pin.at;
    Box box;
    if (pin.way == Way::left)
        box = {x + 1, y - 1 - NUMBER_HEIGHT, x + 1 + wide, y - 1};
    else if (pin.way == Way::right)
        box = {x - 1 - wide, y - 1 - NUMBER_HEIGHT, x - 1, y - 1};
    else if (pin.way == Way::up)
        box = {x + 2, y + 1, x + 2 + wide, y + 1 + NUMBER_HEIGHT};
    else
        box = {x + 2, y - 1 - NUMBER_HEIGHT, x + 2 + wide, y - 1};
    return {pin.number, box, "number"};
}

int up_to_step(int value) { return value >= 0 ? (value + STEP - 1) / STEP * STEP : -(-value / STEP * STEP); }

void finish(Shape &shape, const Part &part, const std::vector<PinNet> &nets, const Box *inside) {
    const std::string words = part.value.empty() ? part.designator : part.designator + " " + part.value;
    const int wide = width_of(words);
    const auto &body = shape.body;
    const auto has = [&](Way way) { return std::ranges::any_of(shape.pins, [&](const DrawnPin &pin) { return pin.way == way; }); };
    int highest = body.top + STEP, lowest = body.bottom - STEP;
    for (const auto &pin : shape.pins)
        if (is_level(pin.way)) {
            highest = std::min(highest, pin.at.y);
            lowest = std::max(lowest, pin.at.y);
        }
    const int middle_x = (body.left + body.right) / 2, middle_y = (body.top + body.bottom) / 2, left = middle_x - wide / 2;
    // Signs of a supply or of ground that stand up or hang down beside the body push the name further out.
    const auto clear_of_signs = [&](Box at, bool upwards) {
        for (bool moves = true; moves;) {
            moves = false;
            for (std::size_t i = 0; i < shape.pins.size(); ++i)
                if (const auto sign = apron(shape.pins[i], nets[i]); overlap(at, sign)) {
                    const int by = upwards ? sign.top - at.bottom : sign.bottom - at.top;
                    at = moved(at, {0, by});
                    moves = true;
                }
        }
        return at;
    };
    Box box;
    if (inside) {
        box = {(inside->left + inside->right - wide) / 2, inside->top, (inside->left + inside->right - wide) / 2 + wide, inside->bottom};
    } else if (!has(Way::up)) {
        const int bottom = std::min(body.top - 4, highest - 14);
        box = clear_of_signs({left, bottom - TEXT_HEIGHT, left + wide, bottom}, true);
    } else if (!has(Way::right)) {
        box = {body.right + 6, middle_y - TEXT_HEIGHT / 2, body.right + 6 + wide, middle_y + TEXT_HEIGHT / 2};
    } else if (!has(Way::down)) {
        const int top = std::max(body.bottom + 4, lowest + 10);
        box = clear_of_signs({left, top, left + wide, top + TEXT_HEIGHT}, false);
    } else {
        box = {body.left - 6 - wide, middle_y - TEXT_HEIGHT / 2, body.left - 6, middle_y + TEXT_HEIGHT / 2};
    }
    shape.texts.push_back({words, box, "label"});
    shape.area = body;
    for (const auto &text : shape.texts)
        shape.area = around(shape.area, text.box);
    for (std::size_t i = 0; i < shape.pins.size(); ++i)
        shape.area = around(shape.area, apron(shape.pins[i], nets[i]));
    shape.area = on_grid(shape.area);
}

bool overlap(const Box &a, const Box &b) { return a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom; }

bool too_close(const Box &a, const Box &b) { return overlap({a.left - 3 * STEP, a.top - 3 * STEP, a.right + 3 * STEP, a.bottom + 3 * STEP}, b); }

Box around(const Box &a, const Box &b) { return {std::min(a.left, b.left), std::min(a.top, b.top), std::max(a.right, b.right), std::max(a.bottom, b.bottom)}; }

At along(Way way) {
    constexpr std::array<At, 4> WAYS = {At{1, 0}, At{0, 1}, At{-1, 0}, At{0, -1}};
    return WAYS[std::size_t(way)];
}

int cells(std::string_view text) {
    int count = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const auto byte = static_cast<unsigned char>(text[i]);
        if ((byte & 0xC0U) == 0x80U)
            continue;
        const bool wide = byte >= 0xF0U || (byte >= 0xE2U && byte <= 0xEFU) || (byte == 0xE1U && i + 1 < text.size() && static_cast<unsigned char>(text[i + 1]) >= 0x84U);
        count += wide ? 2 : 1;
    }
    return count;
}

int width_of(std::string_view text) { return cells(text) * CELL; }

At moved(At one, At by) { return {one.x + by.x, one.y + by.y}; }

Box moved(Box box, At by) { return {box.left + by.x, box.top + by.y, box.right + by.x, box.bottom + by.y}; }

void move(Stroke &stroke, At by) {
    for (auto &point : stroke.points)
        point = moved(point, by);
}

Box box_of(const std::vector<Stroke> &strokes) {
    const auto first = strokes.front().points.front();
    Box box{first.x, first.y, first.x, first.y};
    for (const auto &stroke : strokes)
        for (const auto &point : stroke.points)
            box = around(box, {point.x - stroke.radius, point.y - stroke.radius, point.x + stroke.radius, point.y + stroke.radius});
    return box;
}

std::vector<Shape> shapes_of(const Part &part, const std::string &symbol, const std::vector<PinNet> &nets, const BoxSides &sides, bool iec) {
    const auto plan = plan_of(part, symbol, iec), other = plan_of(part, symbol, !iec);
    const bool fits = plan && other && !(plan->numbers && std::ranges::any_of(part.pins, [](const Pin &pin) { return cells(pin.number) > 2; }));
    if (!fits)
        return {box_shape(part, nets, sides)};
    std::vector<Shape> shapes;
    std::array<int, 4> on_side{};
    for (const auto &lead : plan->leads)
        ++on_side[std::size_t(lead.way)];
    for (const int turn : {0, 2, 1, 3})
        if (turn % 2 == 0 || std::ranges::all_of(on_side, [](int count) { return count < 2; })) // names beside upright pins need the room
            shapes.push_back(shape_of(part, symbol, *plan, *other, turn, nets));
    return shapes;
}

Box apron(const DrawnPin &pin, const PinNet &net) {
    const int wide = std::max(cells(net.name), LEAST_CELLS) * CELL;
    const auto [x, y] = pin.at;
    const int top = y - (pin.bent && net.role == "supply" ? BENT_ROOM : 14), bottom = y + (pin.bent && net.role == "ground" ? BENT_ROOM : 8);
    switch (pin.way) {
    case Way::right:
        return {x, top, x + wide + 16, bottom};
    case Way::left:
        return {x - wide - 16, top, x, bottom};
    case Way::up:
        return {x - wide / 2 - 4, y - UPRIGHT_ROOM, x + wide + 6, y};
    case Way::down:
        break;
    }
    return {x - wide / 2 - 4, y, x + wide + 6, y + UPRIGHT_ROOM};
}

NetLabel label_at(const DrawnPin &pin, const std::string &designator, const std::string &name, std::string_view role) {
    NetLabel label{.pin = designator + "." + pin.number, .at = pin.at, .way = pin.way, .style = "flag", .text = name, .box = {}, .strokes = {}};
    const auto [x, y] = pin.at;
    const int wide = width_of(name);
    if (is_level(pin.way) && !pin.bent) {
        const int out = pin.way == Way::right ? 1 : -1, tail = x + out * 6, end = x + out * (wide + 12);
        label.box = {std::min(tail + out * 2, tail + out * (2 + wide)), y - TEXT_HEIGHT / 2, std::max(tail + out * 2, tail + out * (2 + wide)), y + TEXT_HEIGHT / 2};
        label.strokes = {line({pin.at, {tail, y - 7}, {end, y - 7}, {end, y + 7}, {tail, y + 7}, pin.at})};
        return label;
    }
    const int out = pin.bent ? (role == "supply" ? -1 : 1) : pin.way == Way::up ? -1 : 1;
    const int middle = !pin.bent ? x : x + along(pin.way).x * (std::max(wide / 2, BARS) + 4);
    const auto text_beyond = [&](int from) { // the text begins `from` away from the pin
        const int first = y + out * from, last = first + out * TEXT_HEIGHT;
        label.box = {middle - wide / 2, std::min(first, last), middle - wide / 2 + wide, std::max(first, last)};
    };
    const auto stem = [&](int length) { return pin.bent ? line({pin.at, {middle, y}, {middle, y + out * length}}) : line({pin.at, {x, y + out * length}}); };
    if (role == "ground" && out > 0) {
        label.style = "ground";
        label.strokes = {stem(10), line({{middle - BARS, y + 10}, {middle + BARS, y + 10}}), line({{middle - 6, y + 14}, {middle + 6, y + 14}}), line({{middle - 3, y + 18}, {middle + 3, y + 18}})};
        text_beyond(22);
    } else if (role == "supply" && out < 0) {
        label.style = "supply";
        label.strokes = {stem(14), line({{middle - BARS, y - 14}, {middle + BARS, y - 14}})};
        text_beyond(18);
    } else {
        text_beyond(12);
        const int left = label.box.left - 3, right = label.box.right + 3, first = y + out * 10, last = y + out * 26;
        label.strokes = {stem(10), line({{left, first}, {right, first}, {right, last}, {left, last}, {left, first}})};
    }
    return label;
}

Text caption_at(const DrawnPin &pin, const std::string &name) {
    const int wide = width_of(name);
    const auto [x, y] = pin.at;
    if (pin.way == Way::right)
        return {name, {x + 4, y - 1 - TEXT_HEIGHT, x + 4 + wide, y - 1}, "net"};
    if (pin.way == Way::left)
        return {name, {x - 4 - wide, y - 1 - TEXT_HEIGHT, x - 4, y - 1}, "net"};
    const int top = pin.way == Way::up ? y - 26 : y + 14;
    return {name, {x + 4, top, x + 4 + wide, top + TEXT_HEIGHT}, "net"};
}

} // namespace core::electronics::schematic
