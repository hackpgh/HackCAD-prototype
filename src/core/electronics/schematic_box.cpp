#include "core/electronics/schematic_symbols.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace core::electronics::schematic {
namespace {

constexpr int ROW = 2 * STEP;              ///< From one pin at the side to the next.
constexpr int HEAD = 4 * STEP;             ///< What the names of the pins on top and the name of the part take inside.
constexpr int FOOT = 3 * STEP;             ///< Likewise of the pins below.
constexpr int UNDER_GROUND = 4 * STEP, OVER_SUPPLY = 3 * STEP; ///< More room for the sign that stands beside a row.

const std::string &word_of(const Pin &pin) { return pin.name.empty() ? pin.number : pin.name; }
bool has_number(const Pin &pin) { return !pin.name.empty() && pin.name != pin.number; }

const char *heading_of(std::string_view group) { return group == "analog" ? "Analog" : group == "digital" ? "Digital" : group == "bus" ? "Bus" : "Other"; }

/** A pin or a heading at one side, and its height. */
struct Row {
    std::size_t pin = 0;
    bool heading = false;
    int y = 0;
};

class BoxMaker {
  public:
    BoxMaker(const Part &part, const std::vector<PinNet> &nets, const BoxSides &sides) : m_part(part), m_nets(nets), m_sides(sides) {}

    Shape made() {
        const auto left = rows_of(m_sides.left), right = rows_of(m_sides.right);
        const auto top = across(m_sides.top), bottom = across(m_sides.bottom);
        const int last = std::max(left.empty() ? 0 : left.back().y, right.empty() ? 0 : right.back().y);
        const std::string words = m_part.value.empty() ? m_part.designator : m_part.designator + " " + m_part.value;
        const bool named_inside = !m_sides.top.empty();
        const int side = up_to_step(std::max({(widest(left) + widest(right) + 24) / 2, 20, reach(top, m_sides.top), reach(bottom, m_sides.bottom), named_inside ? width_of(words) / 2 + 4 : 0}));
        m_shape.symbol = "box";
        m_shape.body = {-side, named_inside ? -HEAD : -STEP, side, last + (m_sides.bottom.empty() ? STEP : FOOT)};
        const auto &body = m_shape.body;
        m_shape.strokes.push_back(line({{body.left, body.top}, {body.right, body.top}, {body.right, body.bottom}, {body.left, body.bottom}, {body.left, body.top}}));
        m_shape.pins.resize(m_part.pins.size());
        put_rows(left, Way::left);
        put_rows(right, Way::right);
        put_across(top, m_sides.top, Way::up);
        put_across(bottom, m_sides.bottom, Way::down);
        const Box inside{body.left, body.top + 6 + TEXT_HEIGHT, body.right, body.top + 6 + 2 * TEXT_HEIGHT};
        finish(m_shape, m_part, m_nets, named_inside ? &inside : nullptr);
        return std::move(m_shape);
    }

  private:
    [[nodiscard]] bool on(std::size_t pin, std::string_view role) const { return m_nets[pin].role == role; }
    [[nodiscard]] std::string group_of(std::size_t pin) const { return m_sides.groups.empty() ? std::string() : m_sides.groups[pin]; }

    [[nodiscard]] std::vector<Row> rows_of(const std::vector<std::size_t> &pins) const {
        std::vector<Row> rows;
        int y = 0;
        for (std::size_t i = 0; i < pins.size(); ++i) {
            if (i > 0)
                y += ROW + (on(pins[i - 1], "ground") ? UNDER_GROUND : 0);
            if (const auto group = group_of(pins[i]); !group.empty() && (i == 0 || group != group_of(pins[i - 1]))) {
                rows.push_back({.pin = pins[i], .heading = true, .y = y});
                y += ROW;
            }
            y += i > 0 && on(pins[i], "supply") ? OVER_SUPPLY : 0;
            rows.push_back({.pin = pins[i], .heading = false, .y = y});
        }
        return rows;
    }

    [[nodiscard]] std::string words_of(const Row &row) const { return row.heading ? heading_of(group_of(row.pin)) : word_of(m_part.pins[row.pin]); }

    [[nodiscard]] int widest(const std::vector<Row> &rows) const {
        int wide = 0;
        for (const auto &row : rows)
            wide = std::max(wide, width_of(words_of(row)));
        return wide;
    }

    /** What an upright pin takes to its right; to its left it takes less. */
    [[nodiscard]] int room_of(std::size_t pin) const {
        const auto &one = m_part.pins[pin];
        return std::max({apron({.number = {}, .name = {}, .at = {}, .way = Way::up, .net = {}, .group = {}}, m_nets[pin]).right, width_of(word_of(one)) / 2 + 3, cells(one.number) * NUMBER_WIDTH + 4});
    }
    [[nodiscard]] int room_before(std::size_t pin) const {
        return std::max(-apron({.number = {}, .name = {}, .at = {}, .way = Way::up, .net = {}, .group = {}}, m_nets[pin]).left, width_of(word_of(m_part.pins[pin])) / 2 + 3);
    }

    /** The places across of the pins on top or below, the middle of all near 0. */
    [[nodiscard]] std::vector<int> across(const std::vector<std::size_t> &pins) const {
        std::vector<int> places;
        int end = 0;
        for (const auto pin : pins) {
            places.push_back(up_to_step(end + room_before(pin)));
            end = places.back() + room_of(pin);
        }
        const int shift = up_to_step(end / 2);
        for (auto &place : places)
            place -= shift;
        return places;
    }

    [[nodiscard]] int reach(const std::vector<int> &places, const std::vector<std::size_t> &pins) const {
        return places.empty() ? 0 : std::max(room_before(pins.front()) - places.front(), places.back() + room_of(pins.back()));
    }

    DrawnPin &put_pin(std::size_t index, At at, Way way) {
        auto &pin = m_shape.pins[index];
        pin = pin_at(m_part.pins[index], at, way);
        pin.group = group_of(index);
        return pin;
    }

    void put_rows(const std::vector<Row> &rows, Way way) {
        int number = 0;
        for (const auto &row : rows)
            if (const auto &pin = m_part.pins[row.pin]; has_number(pin))
                number = std::max(number, cells(pin.number) * NUMBER_WIDTH);
        const int lead = std::max(2 * STEP, up_to_step(number + 4));
        const bool left = way == Way::left;
        const int edge = left ? m_shape.body.left : m_shape.body.right, out = left ? edge - lead : edge + lead;
        for (const auto &row : rows) {
            const auto words = words_of(row);
            const int wide = width_of(words), from = left ? edge + 4 : edge - 4 - wide;
            m_shape.texts.push_back({words, {from, row.y - TEXT_HEIGHT / 2, from + wide, row.y + TEXT_HEIGHT / 2}, row.heading ? "group" : "pin"});
            if (row.heading)
                continue;
            auto &pin = put_pin(row.pin, {out, row.y}, way);
            pin.bent = on(row.pin, "ground") || on(row.pin, "supply");
            m_shape.strokes.push_back(line({{out, row.y}, {edge, row.y}}));
            if (has_number(m_part.pins[row.pin]))
                m_shape.texts.push_back(number_text(pin));
        }
    }

    void put_across(const std::vector<int> &places, const std::vector<std::size_t> &pins, Way way) {
        const bool up = way == Way::up;
        const int edge = up ? m_shape.body.top : m_shape.body.bottom, out = up ? edge - 2 * STEP : edge + 2 * STEP;
        for (std::size_t i = 0; i < pins.size(); ++i) {
            const auto &one = m_part.pins[pins[i]];
            const auto &pin = put_pin(pins[i], {places[i], out}, way);
            m_shape.strokes.push_back(line({pin.at, {places[i], edge}}));
            const int wide = width_of(word_of(one)), from = up ? edge + 4 : edge - 4 - TEXT_HEIGHT;
            m_shape.texts.push_back({word_of(one), {places[i] - wide / 2, from, places[i] - wide / 2 + wide, from + TEXT_HEIGHT}, "pin"});
            if (has_number(one))
                m_shape.texts.push_back(number_text(pin));
        }
    }

    const Part &m_part;
    const std::vector<PinNet> &m_nets;
    const BoxSides &m_sides;
    Shape m_shape;
};

} // namespace

Shape box_shape(const Part &part, const std::vector<PinNet> &nets, const BoxSides &sides) { return BoxMaker(part, nets, sides).made(); }

} // namespace core::electronics::schematic
