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

constexpr int CELL = 6, LEAST_CELLS = 5;
constexpr int UPRIGHT_ROOM = 40; ///< Beside a pin that points up or down.
constexpr int TALL_BOX = 8;      ///< From this many pins a box counts round, as an integrated circuit; one with fewer goes from top to bottom twice.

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

Stroke line(std::vector<At> points, bool dashed = false) { return {.kind = Stroke::Kind::line, .points = std::move(points), .radius = 0, .dashed = dashed}; }
Stroke area(std::vector<At> points) { return {.kind = Stroke::Kind::area, .points = std::move(points), .radius = 0, .dashed = false}; }
Stroke circle(At middle, int radius) { return {.kind = Stroke::Kind::circle, .points = {middle}, .radius = radius, .dashed = false}; }

const std::vector<At> ZIGZAG = {{-18, 0}, {-15, -6}, {-9, 6}, {-3, -6}, {3, 6}, {9, -6}, {15, 6}, {18, 0}};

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

std::optional<Plan> led(const Part &part) {
    const auto anode = pin_called(part, "anode"), cathode = pin_called(part, "cathode");
    if (part.pins.size() != 2 || !anode || !cathode)
        return std::nullopt;
    Plan plan;
    add_leads(plan, *anode, *cathode, 14, 30);
    plan.strokes = {circle({0, 0}, 14), line({{-14, 0}, {-6, 0}}), area({{-6, -7}, {-6, 7}, {6, 0}}), line({{6, -7}, {6, 7}}), line({{6, 0}, {14, 0}})};
    for (const int aside : {0, 9}) {
        plan.strokes.push_back(line({{8 + aside, -15}, {16 + aside, -23}}));
        plan.strokes.push_back(area({{20 + aside, -27}, {17 + aside, -20}, {13 + aside, -24}}));
    }
    return plan;
}

std::optional<Plan> potentiometer(const Part &part) {
    const auto wiper = pin_called(part, "wiper"), housing = pin_called(part, "mounting");
    const auto ends = pins_called(part, "end");
    if (!wiper || ends.size() != 2 || part.pins.size() != (housing ? 4u : 3u))
        return std::nullopt;
    Plan plan;
    add_leads(plan, ends[0], ends[1], 18, 40);
    plan.leads.push_back({*wiper, {0, -40}, Way::up});
    plan.wires.push_back(line({{0, -40}, {0, -20}}));
    plan.strokes = {line(ZIGZAG), line({{0, -20}, {0, -10}}), area({{0, -1}, {-4, -10}, {4, -10}})};
    if (housing) {
        plan.strokes.push_back(line({{-24, -14}, {24, -14}, {24, 28}, {-24, 28}, {-24, -14}}, true));
        plan.leads.push_back({*housing, {-40, 20}, Way::left});
        plan.wires.push_back(line({{-40, 20}, {-24, 20}}));
    }
    plan.numbers = true;
    return plan;
}

std::optional<Plan> toggle(const Part &part) {
    const auto common = pin_called(part, "common");
    const auto throws = pins_called(part, "throw");
    if (!common || throws.size() != 2 || part.pins.size() != 3)
        return std::nullopt;
    Plan plan;
    plan.leads = {{*common, {-30, 0}, Way::left}, {throws[0], {30, -10}, Way::right}, {throws[1], {30, 10}, Way::right}};
    plan.wires = {line({{-30, 0}, {-12, 0}}), line({{12, -10}, {30, -10}}), line({{12, 10}, {30, 10}})};
    plan.strokes = {line({{-12, 0}, {8, -6}}), circle({-12, 0}, 2), circle({10, -10}, 2), circle({10, 10}, 2)};
    plan.numbers = true;
    return plan;
}

/** The plan of a symbol for a part, when the pins of the part are those the symbol has. */
std::optional<Plan> plan_of(const Part &part, std::string_view symbol) {
    if (symbol == "led")
        return led(part);
    if (symbol == "potentiometer")
        return potentiometer(part);
    if (symbol == "switch")
        return toggle(part);
    if (part.pins.size() != 2)
        return std::nullopt;
    Plan plan;
    if (symbol == "resistor" || symbol == "photoresistor") {
        add_leads(plan, 0, 1, 18, 30);
        plan.strokes = {line(ZIGZAG)};
        if (symbol == "photoresistor")
            add_arrows(plan.strokes, {-6, -10});
        return plan;
    }
    if (symbol == "button") {
        add_leads(plan, 0, 1, 15, 30);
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

bool level(Way way) { return way == Way::left || way == Way::right; }

/** The number of a pin above its lead, or right of one that is upright. */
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

/** Outward to the grid. */
Box on_grid(const Box &box) { return {-up_to_step(-box.left), -up_to_step(-box.top), up_to_step(box.right), up_to_step(box.bottom)}; }

/** Puts the designator and the value beside the body, on the first side without a pin, and works out the room of all. */
void finish(Shape &shape, const Part &part, const std::vector<std::string> &names) {
    const std::string words = part.value.empty() ? part.designator : part.designator + " " + part.value;
    const int wide = width_of(words);
    const auto &body = shape.body;
    const auto has = [&](Way way) { return std::ranges::any_of(shape.pins, [&](const DrawnPin &pin) { return pin.way == way; }); };
    int highest = body.top + STEP, lowest = body.bottom - STEP;
    for (const auto &pin : shape.pins)
        if (level(pin.way)) {
            highest = std::min(highest, pin.at.y);
            lowest = std::max(lowest, pin.at.y);
        }
    const int middle_x = (body.left + body.right) / 2, middle_y = (body.top + body.bottom) / 2, left = middle_x - wide / 2;
    Box box;
    if (!has(Way::up)) {
        const int bottom = std::min(body.top - 4, highest - 14);
        box = {left, bottom - TEXT_HEIGHT, left + wide, bottom};
    } else if (!has(Way::right)) {
        box = {body.right + 6, middle_y - TEXT_HEIGHT / 2, body.right + 6 + wide, middle_y + TEXT_HEIGHT / 2};
    } else if (!has(Way::down)) {
        const int top = std::max(body.bottom + 4, lowest + 10);
        box = {left, top, left + wide, top + TEXT_HEIGHT};
    } else {
        box = {body.left - 6 - wide, middle_y - TEXT_HEIGHT / 2, body.left - 6, middle_y + TEXT_HEIGHT / 2};
    }
    shape.texts.push_back({words, box, "label"});
    shape.area = body;
    for (const auto &text : shape.texts)
        shape.area = around(shape.area, text.box);
    for (std::size_t i = 0; i < shape.pins.size(); ++i)
        shape.area = around(shape.area, apron(shape.pins[i], names[i]));
    shape.area = on_grid(shape.area);
}

DrawnPin pin_at(const Pin &pin, At at, Way way) { return {.number = pin.number, .name = pin.name, .at = at, .way = way, .net = {}}; }

Shape shape_of(const Part &part, const std::string &symbol, const Plan &plan, int turn, const std::vector<std::string> &names) {
    Shape shape{.symbol = symbol, .turn = turn, .body = {}, .area = {}, .pins = std::vector<DrawnPin>(part.pins.size()), .strokes = {}, .texts = {}};
    for (const auto &lead : plan.leads)
        shape.pins[lead.pin] = pin_at(part.pins[lead.pin], turned(lead.at, turn), Way((int(lead.way) + turn) % 4));
    shape.strokes = plan.strokes;
    const auto body_strokes = shape.strokes.size();
    shape.strokes.insert(shape.strokes.end(), plan.wires.begin(), plan.wires.end());
    for (auto &stroke : shape.strokes)
        for (auto &point : stroke.points)
            point = turned(point, turn);
    shape.body = box_of({shape.strokes.begin(), shape.strokes.begin() + std::ptrdiff_t(body_strokes)});
    shape.texts = plan.marks; // in the middle, where a turn leaves them
    if (plan.numbers)
        for (const auto &pin : shape.pins)
            shape.texts.push_back(number_text(pin));
    finish(shape, part, names);
    return shape;
}

/** A box with the names of its pins inside, and their numbers outside where these say something else. */
Shape box_shape(const Part &part, const std::vector<std::string> &names) {
    const auto count = part.pins.size(), half = (count + 1) / 2;
    int name_left = 0, name_right = 0, number = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const auto &pin = part.pins[i];
        auto &wide = i < half ? name_left : name_right;
        wide = std::max(wide, width_of(pin.name.empty() ? pin.number : pin.name));
        if (!pin.name.empty() && pin.name != pin.number)
            number = std::max(number, cells(pin.number) * NUMBER_WIDTH);
    }
    const int side = up_to_step(std::max({(name_left + name_right + 24) / 2, 20}));
    const int lead = std::max(2 * STEP, up_to_step(number + 4)), rows = int(std::max<std::size_t>(half, 1));
    Shape shape{.symbol = "box", .turn = 0, .body = {-side, -STEP, side, (2 * rows - 1) * STEP}, .area = {}, .pins = {}, .strokes = {}, .texts = {}};
    const auto &body = shape.body;
    shape.strokes.push_back(line({{body.left, body.top}, {body.right, body.top}, {body.right, body.bottom}, {body.left, body.bottom}, {body.left, body.top}}));
    for (std::size_t i = 0; i < count; ++i) {
        const auto &pin = part.pins[i];
        const bool left = i < half;
        const auto row = left ? i : count >= TALL_BOX ? count - 1 - i : i - half;
        const int y = int(row) * 2 * STEP, edge = left ? body.left : body.right, out = left ? edge - lead : edge + lead;
        shape.pins.push_back(pin_at(pin, {out, y}, left ? Way::left : Way::right));
        shape.strokes.push_back(line({{out, y}, {edge, y}}));
        const auto &name = pin.name.empty() ? pin.number : pin.name;
        const int wide = width_of(name), from = left ? edge + 4 : edge - 4 - wide;
        shape.texts.push_back({name, {from, y - TEXT_HEIGHT / 2, from + wide, y + TEXT_HEIGHT / 2}, "pin"});
        if (!pin.name.empty() && pin.name != pin.number)
            shape.texts.push_back(number_text(shape.pins.back()));
    }
    finish(shape, part, names);
    return shape;
}

} // namespace

bool is_symbol(std::string_view name) { return std::ranges::find(SYMBOLS, name) != SYMBOLS.end(); }

bool overlap(const Box &a, const Box &b) { return a.left < b.right && b.left < a.right && a.top < b.bottom && b.top < a.bottom; }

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

std::vector<Shape> shapes_of(const Part &part, const std::string &symbol, const std::vector<std::string> &names) {
    const auto plan = plan_of(part, symbol);
    const bool fits = plan && !(plan->numbers && std::ranges::any_of(part.pins, [](const Pin &pin) { return cells(pin.number) > 2; }));
    if (!fits)
        return {box_shape(part, names)};
    std::vector<Shape> shapes;
    std::array<int, 4> on_side{};
    for (const auto &lead : plan->leads)
        ++on_side[std::size_t(lead.way)];
    for (const int turn : {0, 2, 1, 3})
        if (turn % 2 == 0 || std::ranges::all_of(on_side, [](int count) { return count < 2; })) // names beside upright pins need the room
            shapes.push_back(shape_of(part, symbol, *plan, turn, names));
    return shapes;
}

Box apron(const DrawnPin &pin, std::string_view name) {
    const int wide = std::max(cells(name), LEAST_CELLS) * CELL;
    const auto [x, y] = pin.at;
    switch (pin.way) {
    case Way::right:
        return {x, y - 14, x + wide + 16, y + 8};
    case Way::left:
        return {x - wide - 16, y - 14, x, y + 8};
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
    if (level(pin.way)) {
        const int out = pin.way == Way::right ? 1 : -1, tail = x + out * 6, end = x + out * (wide + 12);
        label.box = {std::min(tail + out * 2, tail + out * (2 + wide)), y - TEXT_HEIGHT / 2, std::max(tail + out * 2, tail + out * (2 + wide)), y + TEXT_HEIGHT / 2};
        label.strokes = {line({pin.at, {tail, y - 7}, {end, y - 7}, {end, y + 7}, {tail, y + 7}, pin.at})};
        return label;
    }
    const int out = pin.way == Way::up ? -1 : 1;
    const auto text_beyond = [&](int from) { // the text begins `from` away from the pin
        const int first = y + out * from, last = first + out * TEXT_HEIGHT;
        label.box = {x - wide / 2, std::min(first, last), x - wide / 2 + wide, std::max(first, last)};
    };
    if (role == "ground" && pin.way == Way::down) {
        label.style = "ground";
        label.strokes = {line({pin.at, {x, y + 10}}), line({{x - 9, y + 10}, {x + 9, y + 10}}), line({{x - 6, y + 14}, {x + 6, y + 14}}), line({{x - 3, y + 18}, {x + 3, y + 18}})};
        text_beyond(22);
    } else if (role == "supply" && pin.way == Way::up) {
        label.style = "supply";
        label.strokes = {line({pin.at, {x, y - 14}}), line({{x - 9, y - 14}, {x + 9, y - 14}})};
        text_beyond(18);
    } else {
        text_beyond(12);
        const int left = label.box.left - 3, right = label.box.right + 3, first = y + out * 10, last = y + out * 26;
        label.strokes = {line({pin.at, {x, first}}), line({{left, first}, {right, first}, {right, last}, {left, last}, {left, first}})};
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
