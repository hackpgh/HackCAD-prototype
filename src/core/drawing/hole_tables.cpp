#include "core/drawing/hole_tables.h"

#include "core/drawing/dimension_layout.h"
#include "core/drawing/layout.h"
#include "core/drawing/shown.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using kernel::Point2;

constexpr double PI = std::numbers::pi;
constexpr std::array<const char *, COLUMNS> NAMES{"Hole", "X", "Y", "Size", "Depth"};
/** How high a row is, and the room beside the text of a cell (mm on paper). */
constexpr double ROW = 6, PADDING = 1.5;
/** A table is put on a grid as fine as this, this far from what is there (mm on paper). */
constexpr double GRID = 5, CLEAR = 3;
/** A tag is tried at these distances from the rim of its hole, this far apart, in this many directions; from farther than LEADER a line leads to it. */
constexpr double NEAREST = 0.5, STEP = 1.5, FARTHEST = 40, LEADER = 3;
constexpr int DIRECTIONS = 24;

std::string position(double at, const Display &display) { return show_length(std::abs(at) < 1e-6 ? 0 : at, display).text; }

/** A place of a sheet whose bodies are all there. */
std::optional<Place> whole_place(const Evaluated &evaluated, const Sheet &sheet, const std::string &view) {
    auto place = place_in(evaluated, sheet, view);
    if (!place || !place->gathered.failed.empty())
        return std::nullopt;
    return place;
}

std::vector<FacingHole> facing_in(const Evaluated &evaluated, const Place &place) { return facing(holes_of(evaluated, place.gathered), place); }

/** The rows of a table without their places, in the order of their tags. */
std::vector<LaidRow> rows_of(const HoleTable &table, const std::vector<FacingHole> &holes, const Point2 &origin, const Place &place, const Display &display) {
    const auto tags = tagged(table.tags, holes);
    std::vector<std::size_t> order(holes.size());
    for (std::size_t i = 0; i < order.size(); ++i)
        order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        const auto &one = tags[a], &other = tags[b];
        return std::tuple(one.letter.size(), one.letter, one.number) < std::tuple(other.letter.size(), other.letter, other.number);
    });
    std::vector<LaidRow> rows;
    for (const auto i : order) {
        const auto &hole = holes[i];
        rows.push_back({.hole = hole.key,
                        .cells = {tags[i].text(), position(hole.at.x - origin.x, display), position(hole.at.y - origin.y, display),
                                  size_text(hole, display), hole.through ? "THRU" : show_length(hole.depth, display).text},
                        .row = {},
                        .tag = {},
                        .leader = {},
                        .at = place.paper.at(hole.at),
                        .radius = hole.widest * place.paper.scale});
    }
    return rows;
}

/** Gives a table and its rows their places from its upper left corner on. */
void put_rows(LaidTable &laid, const Point2 &corner, double most) {
    const auto wide = [](const std::string &text) { return label_around({}, text).width + 2 * PADDING; };
    double width = 0;
    for (std::size_t i = 0; i < COLUMNS; ++i) {
        laid.widths[i] = wide(NAMES[i]);
        for (const auto &row : laid.rows)
            laid.widths[i] = std::max(laid.widths[i], wide(row.cells[i]));
        width += laid.widths[i];
    }
    if (!laid.message.empty() && width < wide(laid.message)) {
        laid.widths.back() += wide(laid.message) - width;
        width = wide(laid.message);
    }
    const auto in_block = std::max<std::size_t>(1, static_cast<std::size_t>(most / ROW) - 1);
    const auto blocks = std::max<std::size_t>(1, (laid.rows.size() + in_block - 1) / in_block);
    const auto lines = laid.rows.empty() ? 1 : std::min(in_block, laid.rows.size()); // one for the message
    laid.heads.clear();
    const auto cell = [&](std::size_t block, std::size_t line) {
        return Rect{.x = corner.x + static_cast<double>(block) * width, .y = corner.y - static_cast<double>(line + 1) * ROW, .width = width, .height = ROW};
    };
    for (std::size_t block = 0; block < blocks; ++block)
        laid.heads.push_back(cell(block, 0));
    for (std::size_t i = 0; i < laid.rows.size(); ++i)
        laid.rows[i].row = cell(i / in_block, i % in_block + 1);
    const double height = static_cast<double>(lines + 1) * ROW;
    laid.rect = {.x = corner.x, .y = corner.y - height, .width = static_cast<double>(blocks) * width, .height = height};
}

/** A table with its rows, but without places for the tags. */
LaidTable laid_table(const HoleTable &table, const Evaluated &evaluated, const Sheet &sheet) {
    LaidTable laid{.id = table.id, .view = table.view, .rect = {}, .heads = {}, .rows = {}, .origin = {}, .picked = table.origin.has_value(), .message = {}};
    if (const auto place = whole_place(evaluated, sheet, table.view)) {
        auto origin = place->box.first;
        if (table.origin) {
            const auto found = held(evaluated, sheet, place->outlook.look, *table.origin);
            laid.origin_gone = !found || found->guessed;
            origin = laid.origin_gone ? table.origin_at : found->at;
        }
        laid.origin = place->paper.at(origin);
        laid.rows = rows_of(table, facing_in(evaluated, *place), origin, *place, display_of(evaluated.model));
        if (laid.rows.empty())
            laid.message = NO_HOLES;
    } else {
        laid.failed = true;
        laid.message = "The part of this view could not be rebuilt";
    }
    put_rows(laid, {table.x, table.y}, border_of(paper_of(sheet.size, sheet.portrait).value_or(Point2{})).height);
    return laid;
}

bool covers(const Rect &rect, const std::vector<Stroke> &lines) {
    return std::any_of(lines.begin(), lines.end(), [&](const Stroke &line) { return crosses(line, rect); });
}

bool covers(const Rect &rect, const std::vector<Rect> &others) {
    return std::any_of(others.begin(), others.end(), [&](const Rect &other) { return overlap(other, rect); });
}

Point2 nearest(const Rect &rect, const Point2 &to) {
    return {std::clamp(to.x, rect.x, rect.x + rect.width), std::clamp(to.y, rect.y, rect.y + rect.height)};
}

/** Finds a place for a tag beside its hole (C5): one that covers nothing, else at least no edge, else no other text. */
void put_tag(LaidRow &row, const std::vector<LaidRow> &rows, const Room &room) {
    const auto text = label_around({}, row.cells.front());
    const auto in_a_hole = [&](const Rect &rect) {
        return std::any_of(rows.begin(), rows.end(), [&](const LaidRow &other) {
            const auto close = nearest(rect, other.at);
            return std::hypot(close.x - other.at.x, close.y - other.at.y) < other.radius;
        });
    };
    for (const int strict : {2, 1, 0})
        for (double out = NEAREST; out <= FARTHEST; out += STEP)
            for (int i = 0; i < DIRECTIONS; ++i) { // from 45 degrees on, to both sides in turn
                const double angle = PI / 4 + (i % 2 ? 1 : -1) * ((i + 1) / 2) * 2 * PI / DIRECTIONS;
                const Point2 way{std::cos(angle), std::sin(angle)};
                // As far out as the text needs to leave the circle free.
                const double reach = row.radius + out + std::min(std::abs(way.x) > 1e-9 ? text.width / 2 / std::abs(way.x) : 1e300,
                                                                 std::abs(way.y) > 1e-9 ? text.height / 2 / std::abs(way.y) : 1e300);
                const Rect rect{.x = row.at.x + way.x * reach - text.width / 2, .y = row.at.y + way.y * reach - text.height / 2, .width = text.width, .height = text.height};
                if (!inside(rect, room.border) || covers(rect, room.labels) || (strict > 0 && (in_a_hole(rect) || covers(rect, room.edges))) ||
                    (strict > 1 && (covers(rect, room.lines) || covers(rect, room.extensions))))
                    continue;
                row.tag = rect;
                const auto end = nearest(rect, row.at);
                if (const double away = std::hypot(end.x - row.at.x, end.y - row.at.y); away > row.radius + LEADER)
                    row.leader = Stroke{{row.at.x + (end.x - row.at.x) * row.radius / away, row.at.y + (end.y - row.at.y) * row.radius / away}, end};
                return;
            }
    row.tag = {.x = row.at.x - text.width / 2, .y = row.at.y - text.height / 2, .width = text.width, .height = text.height};
}

} // namespace

std::vector<LaidTable> lay_out(const Evaluated &evaluated, const Sheet &sheet, Page &page) {
    std::vector<LaidTable> all;
    for (const auto &table : sheet.hole_tables) {
        all.push_back(laid_table(table, evaluated, sheet));
        page.room.labels.push_back(all.back().rect);
    }
    for (auto &table : all)
        for (auto &row : table.rows) {
            put_tag(row, table.rows, page.room);
            page.room.labels.push_back(row.tag);
            if (row.leader)
                page.room.lines.push_back(*row.leader);
        }
    return all;
}

void find_place(HoleTable &table, const Evaluated &evaluated, const Sheet &sheet, const Page &page) {
    const auto &border = page.room.border;
    const auto rect = laid_table(table, evaluated, sheet).rect;
    const double right = border.x + border.width - rect.width, top = border.y + border.height;
    table.x = std::max(border.x, right);
    table.y = top;
    for (double y = top; y - rect.height >= border.y; y -= GRID)
        for (double x = right; x >= border.x; x -= GRID) {
            const Rect wide{.x = x - CLEAR, .y = y - rect.height - CLEAR, .width = rect.width + 2 * CLEAR, .height = rect.height + 2 * CLEAR};
            if (covers(wide, page.room.labels) || covers(wide, page.room.views) || covers(wide, page.room.lines) || covers(wide, page.room.extensions))
                continue;
            table.x = x;
            table.y = y;
            return;
        }
}

void note(HoleTable &table, const Evaluated &evaluated, const Sheet &sheet) {
    const auto place = whole_place(evaluated, sheet, table.view);
    if (!place)
        return;
    table.tags = tagged(table.tags, facing_in(evaluated, *place));
    if (!table.origin)
        return;
    if (auto found = held(evaluated, sheet, place->outlook.look, *table.origin); found && !found->guessed) {
        table.origin = std::move(found->anchor);
        table.origin_at = found->at;
    }
}

json::Array to_json(const std::vector<LaidTable> &tables) {
    json::Array all;
    for (const auto &table : tables) {
        json::Array columns, heads, rows;
        for (std::size_t i = 0; i < COLUMNS; ++i)
            columns.push_back({json::Object{{"name", text(NAMES[i])}, {"width", number(table.widths[i])}}});
        for (const auto &head : table.heads)
            heads.push_back(rect_json(head));
        for (const auto &row : table.rows) {
            json::Object one{{"hole", text(row.hole)},        {"tag", text(row.cells[0])},      {"x", text(row.cells[1])},
                             {"y", text(row.cells[2])},       {"size", text(row.cells[3])},     {"depth", text(row.cells[4])},
                             {"row", rect_json(row.row)},     {"rect", rect_json(row.tag)},     {"circle", {numbers_json({row.at.x, row.at.y, row.radius})}}};
            if (row.leader)
                one.emplace("leader", json::Value{numbers_json({row.leader->from.x, row.leader->from.y, row.leader->to.x, row.leader->to.y})});
            rows.push_back({std::move(one)});
        }
        all.push_back({json::Object{{"id", text(table.id)},
                                    {"view", text(table.view)},
                                    {"state", text(table.failed ? "failed" : "ok")},
                                    {"message", text(table.message)},
                                    {"rect", rect_json(table.rect)},
                                    {"height", number(TEXT_HEIGHT)},
                                    {"columns", {std::move(columns)}},
                                    {"heads", {std::move(heads)}},
                                    {"rows", {std::move(rows)}},
                                    {"origin", point_json(table.origin)},
                                    {"picked", {table.picked}},
                                    {"originGone", {table.origin_gone}}}});
    }
    return all;
}

} // namespace core::drawing
