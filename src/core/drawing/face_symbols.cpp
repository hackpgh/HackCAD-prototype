#include "core/drawing/face_symbols.h"

#include "core/drawing/dimension_room.h"
#include "core/drawing/face_lines.h"
#include "core/drawing/shown.h"
#include "core/kernel/anatomy.h"
#include "core/marks/face_marks.h"
#include "core/tolerance/tolerance.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using kernel::Point2;
using Kind = LaidSymbol::Kind;

/** The finish symbol: the heights of its two legs at 60 degrees, the room beside its text, and below one that stands on a leader. */
constexpr double SHORT_LEG = 4, LONG_LEG = 8, BESIDE = 0.8, CLEAR = 2;
/** The box of a datum, and its triangle: how high, and half its base. */
constexpr double BOX = 7, TRIANGLE = 3, HALF_BASE = 1.75;
/** Between the frame and the bend of its line, and half the width of an arrow. */
constexpr double SHOULDER = 3, HALF_ARROW = 0.6;
/** How far symbols go from their face, and in which directions they look for room. */
constexpr double NEAREST = 6, STEP = 3, FARTHEST = 42, TURN = std::numbers::pi / 18;
constexpr int TURNS = 17;
/** The text that names the standards. */
constexpr double SMALL = 2.5, NOTE_ROW = 4;
/** An upright way: up to this much aslant. */
constexpr double UPRIGHT = 0.999;

Point2 plus(const Point2 &a, const Point2 &way, double length) { return {a.x + way.x * length, a.y + way.y * length}; }

double width_of_text(const std::string &text) { return label_around({}, text).width; }

SymbolText text_at(const Point2 &middle, const std::string &text) { return {.text = text, .rect = label_around(middle, text)}; }

/** A filled triangle with its tip at a place, that points one way. */
std::array<Point2, 3> tip(const Point2 &at, const Point2 &way, double length, double half) {
    const Point2 back = plus(at, way, -length), side{-way.y, way.x};
    return {at, plus(back, side, half), plus(back, side, -half)};
}

/** A line that leads to a face, with its arrow. */
void lead(Ink &ink, const Point2 &from, const Point2 &to) {
    const double length = std::hypot(to.x - from.x, to.y - from.y);
    ink.lines.push_back({from, to});
    if (length > 1e-6)
        ink.filled.push_back(tip(to, {(to.x - from.x) / length, (to.y - from.y) / length}, ARROW, HALF_ARROW));
}

/** The symbol for a machined surface with its value, that stands with its tip on a place (ISO 1302: the bar asks for machining). */
LaidSymbol finish_at(const Point2 &at, const std::string &text) {
    const double slope = 1 / std::numbers::sqrt3, width = width_of_text(text);
    const Point2 left{at.x - SHORT_LEG * slope, at.y + SHORT_LEG}, top{at.x + LONG_LEG * slope, at.y + LONG_LEG};
    LaidSymbol symbol{.kind = Kind::finish, .text = text};
    const double right = top.x + 2 * BESIDE + width;
    symbol.ink.lines = {{left, at}, {at, top}, {left, {at.x + SHORT_LEG * slope, left.y}}, {top, {right, top.y}}};
    symbol.ink.texts.push_back(text_at({top.x + BESIDE + width / 2, top.y - BESIDE - TEXT_HEIGHT / 2}, text));
    symbol.rect = {.x = left.x, .y = at.y, .width = right - left.x, .height = LONG_LEG};
    return symbol;
}

/** The same beside its face, on the end of a line that leads there. */
LaidSymbol finish_beside(const Touch &touch, const Point2 &way, double length, const std::string &text) {
    const auto at = plus(touch.at, way, length);
    auto symbol = finish_at(at, text);
    symbol.ink.lines.push_back({{symbol.rect.x, at.y}, {at.x + SHORT_LEG, at.y}}); // the shelf that it stands on
    lead(symbol.ink, at, touch.at);
    symbol.rect.y -= CLEAR; // on the line of another face it would seem to be about that one
    symbol.rect.height += CLEAR;
    return symbol;
}

/** The letter of a datum in its box, on a triangle that stands on the face. */
LaidSymbol datum_at(const Touch &touch, double length, const std::string &letter) {
    const auto &way = touch.out;
    const double half = BOX / 2, reach = half / std::max(std::abs(way.x), std::abs(way.y));
    const auto middle = plus(touch.at, way, length + reach);
    LaidSymbol symbol{.kind = Kind::datum, .text = "Datum " + letter};
    symbol.rect = {.x = middle.x - half, .y = middle.y - half, .width = BOX, .height = BOX};
    const auto &[x, y, width, height] = symbol.rect;
    symbol.ink.lines = {{{x, y}, {x + width, y}}, {{x + width, y}, {x + width, y + height}}, {{x + width, y + height}, {x, y + height}}, {{x, y + height}, {x, y}}};
    symbol.ink.lines.push_back({plus(touch.at, way, TRIANGLE), plus(touch.at, way, length)});
    symbol.ink.filled.push_back(tip(plus(touch.at, way, TRIANGLE), way, TRIANGLE, HALF_BASE));
    symbol.ink.texts.push_back(text_at(middle, letter));
    return symbol;
}

/** The symbols of ASME Y14.5 for the characteristics, around the middle of their cell. */
void draw(Ink &ink, const std::string &characteristic, const Point2 &at) {
    const auto line = [&](double x1, double y1, double x2, double y2) { ink.lines.push_back({{at.x + x1, at.y + y1}, {at.x + x2, at.y + y2}}); };
    const auto circle = [&](double radius) { ink.bows.push_back({.centre = at, .radius = radius, .start = 0, .sweep = 2 * std::numbers::pi}); };
    if (characteristic == "flatness") {
        line(-2.6, -1.2, 1.4, -1.2);
        line(1.4, -1.2, 2.6, 1.2);
        line(2.6, 1.2, -1.4, 1.2);
        line(-1.4, 1.2, -2.6, -1.2);
    } else if (characteristic == "circularity") {
        circle(1.8);
    } else if (characteristic == "perpendicularity") {
        line(-2.2, -1.8, 2.2, -1.8);
        line(0, -1.8, 0, 2);
    } else if (characteristic == "parallelism") {
        line(-1.9, -2, -0.1, 2);
        line(0.1, -2, 1.9, 2);
    } else if (characteristic == "position") {
        circle(1.4);
        line(-2.5, 0, 2.5, 0);
        line(0, -2.5, 0, 2.5);
    } else if (characteristic == "runout") {
        line(-1.8, -1.8, 1, 1);
        const double slant = std::numbers::sqrt2 / 2;
        ink.filled.push_back(tip({at.x + 1.9, at.y + 1.9}, {slant, slant}, 2, 0.8));
    }
}

std::string value_text(const GeometricTolerance &frame, kernel::Form form, const Display &display) {
    return (around_axis(frame.characteristic, form) ? "\u2300" : "") + tolerance::exact_text(frame.value, display);
}

/** A frame where the member put it, with the line to the place of its face that is best for it. */
LaidSymbol frame_at(const GeometricTolerance &frame, kernel::Form form, const Display &display, const std::vector<Touch> &touches) {
    LaidSymbol symbol{.kind = Kind::frame, .id = frame.id, .view = frame.view, .characteristic = frame.characteristic};
    const auto value = value_text(frame, form, display);
    const auto *rule = characteristic_named(frame.characteristic);
    symbol.text = (rule ? rule->name : frame.characteristic) + std::string(" ") + value;
    const double width = width_of(frame, form, display), top = frame.y, low = top - FRAME_HEIGHT, middle = low + FRAME_HEIGHT / 2;
    symbol.rect = {.x = frame.x, .y = low, .width = width, .height = FRAME_HEIGHT};
    auto &ink = symbol.ink;
    ink.lines = {{{frame.x, low}, {frame.x + width, low}}, {{frame.x, top}, {frame.x + width, top}}, {{frame.x, low}, {frame.x, top}}};
    double x = frame.x;
    const auto cell = [&](double wide) {
        const double from = x;
        x += wide;
        ink.lines.push_back({{x, low}, {x, top}});
        return Point2{from + wide / 2, middle};
    };
    draw(ink, frame.characteristic, cell(FRAME_HEIGHT));
    ink.texts.push_back(text_at(cell(width - FRAME_HEIGHT * (1 + static_cast<double>(frame.datums.size()))), value));
    for (std::size_t i = 0; i < frame.datums.size(); ++i) {
        ink.texts.push_back(text_at(cell(FRAME_HEIGHT), frame.datums[i]));
        symbol.text += (i == 0 ? " to " : ", ") + frame.datums[i];
    }
    std::optional<std::pair<double, std::pair<Point2, Point2>>> best;
    for (const auto &touch : touches)
        for (const double side : {-1.0, 1.0}) {
            const Point2 end{side < 0 ? frame.x : frame.x + width, middle}, bend{end.x + side * SHOULDER, middle}, way{bend.x - touch.at.x, bend.y - touch.at.y};
            double cost = std::hypot(way.x, way.y);
            if (way.x * touch.out.x + way.y * touch.out.y <= 0)
                cost += 1000; // it would come through the material
            if ((touch.at.x - end.x) * side < 0)
                cost += 500; // it would run back below the frame
            if (!best || cost < best->first)
                best = {cost, {end, touch.at}};
        }
    if (best) {
        const auto &[end, at] = best->second;
        const Point2 bend{end.x + (end.x > frame.x ? SHOULDER : -SHOULDER), middle};
        ink.lines.push_back({end, bend});
        lead(ink, bend, at);
    }
    return symbol;
}

/** Whether a symbol fits; the strictest asks for room outside the views, the least strict only that no text is covered. */
bool fits(const LaidSymbol &symbol, const Room &room, int strict) {
    return inside(symbol.rect, room.border) && !covers(symbol.rect, room.labels) && (strict < 3 || !covers(symbol.rect, room.views)) &&
           (strict < 1 || !covers(symbol.rect, room.edges)) && (strict < 2 || (!covers(symbol.rect, room.lines) && !covers(symbol.rect, room.extensions)));
}

/** A place in a view where the face of a symbol is. */
struct Spot {
    std::string view;
    Touch touch;
};

/** All of a face on a sheet, straight lines before circles. */
std::vector<Spot> spots_of(const Evaluated &evaluated, const Page &page, const marks::MarkNow &face) {
    std::vector<Spot> spots;
    for (const auto &view : page.views)
        for (const auto &touch : touches(evaluated, view, face.body, face.numbers))
            spots.push_back({view.kind, touch});
    std::stable_partition(spots.begin(), spots.end(), [](const Spot &spot) { return !spot.touch.round; });
    return spots;
}

/** The first symbol that fits of those that `make` gives for a spot, a way to go from there and how far. */
template <typename Make> std::optional<LaidSymbol> search(const std::vector<Spot> &spots, const Room &room, int turns, Make make) {
    for (int strict = 3; strict >= 0; --strict)
        for (double length = NEAREST; length <= FARTHEST; length += STEP)
            for (const auto &spot : spots)
                for (int i = 0; i < turns; ++i) { // straight out first, then to both sides in turn
                    const double angle = std::atan2(spot.touch.out.y, spot.touch.out.x) + (i % 2 ? 1 : -1) * ((i + 1) / 2) * TURN;
                    auto symbol = make(spot.touch, Point2{std::cos(angle), std::sin(angle)}, length);
                    if (!fits(symbol, room, strict))
                        continue;
                    symbol.view = spot.view;
                    return symbol;
                }
    return std::nullopt;
}

std::optional<LaidSymbol> finish_of(const std::vector<Spot> &spots, const Room &room, const std::string &text) {
    for (const auto &spot : spots)
        if (!spot.touch.round && spot.touch.out.y > UPRIGHT) // on a line that looks up it stands without another line
            if (auto symbol = finish_at(spot.touch.at, text); fits({.rect = {symbol.rect.x, symbol.rect.y + 0.3, symbol.rect.width, symbol.rect.height - 0.3}}, room, 2)) {
                symbol.view = spot.view;
                return symbol;
            }
    return search(spots, room, TURNS, [&](const Touch &touch, const Point2 &way, double length) { return finish_beside(touch, way, length, text); });
}

void take(Room &room, const LaidSymbol &symbol) {
    room.labels.push_back(symbol.rect);
    room.lines.insert(room.lines.end(), symbol.ink.lines.begin(), symbol.ink.lines.end());
}

/** A line of small text at the lower left, above what is there. */
SymbolText note_on(Page &page, const std::string &text) {
    const auto &border = page.room.border;
    Rect rect{.x = border.x + 1, .y = border.y + 1, .width = width_of_text(text) * SMALL / TEXT_HEIGHT, .height = NOTE_ROW};
    while (covers(rect, page.room.labels) && rect.y + 2 * rect.height < border.y + border.height)
        rect.y += 1;
    page.room.labels.push_back(rect);
    return {.text = text, .rect = rect, .height = SMALL};
}

} // namespace

std::optional<FaceForm> form_of(const Evaluated &evaluated, const marks::MarkNow &face) {
    const auto body = face.stands() ? evaluated.bodies(face.body) : nullptr;
    const auto looks = body ? kernel::looks(body->shape(), kernel::Part::face, {face.numbers.front()}) : kernel::Result<std::vector<kernel::Looks>>(std::vector<kernel::Looks>{});
    if (!looks || looks->empty())
        return std::nullopt;
    return FaceForm{looks->front().form, looks->front().direction};
}

Datums datums_of(const Evaluated &evaluated, const marks::MarkNow &face, const std::vector<std::string> &letters) {
    Datums datums;
    const auto part = marks::part_of(evaluated.model, face.mark.face);
    const auto all = marks::marks_of(evaluated.model);
    for (const auto &letter : letters) {
        const auto found = std::find_if(all.begin(), all.end(), [&](const auto &one) { return one.datum == letter && marks::part_of(evaluated.model, one.face) == part; });
        const auto now = found == all.end() ? marks::MarkNow{} : marks::face_now(evaluated.plan, evaluated.bodies, found->face);
        if (const auto form = form_of(evaluated, now)) {
            datums.forms.push_back(*form);
            datums.own = datums.own || (!face.numbers.empty() && now.has(face.body, face.numbers.front()));
        } else if (datums.missing.empty()) {
            datums.missing = letter;
        }
    }
    return datums;
}

FrameNow frame_now(const Evaluated &evaluated, const GeometricTolerance &frame) {
    FrameNow now{.face = marks::face_now(evaluated.plan, evaluated.bodies, frame.face), .form = {}, .message = {}};
    if (const auto form = form_of(evaluated, now.face)) {
        now.form = *form;
    } else {
        now.message = "The face this belongs to is gone";
        if (frame.face.seen)
            now.form = {frame.face.seen->looks.form, frame.face.seen->looks.direction};
        return now;
    }
    const auto datums = datums_of(evaluated, now.face, frame.datums);
    now.missing = datums.missing;
    if (!datums.missing.empty())
        now.message = "Datum " + datums.missing + " is gone";
    else if (now.message = misfit(frame.characteristic, now.form); now.message.empty())
        now.message = misfit(frame.characteristic, now.form, frame.datums, datums.forms);
    return now;
}

double width_of(const GeometricTolerance &frame, kernel::Form form, const Display &display) {
    return FRAME_HEIGHT * (1 + static_cast<double>(frame.datums.size())) + std::max(FRAME_HEIGHT, width_of_text(value_text(frame, form, display)));
}

LaidSymbols symbols_on(const Evaluated &evaluated, const Sheet &sheet, Page &page, bool right_only) {
    LaidSymbols laid;
    const auto display = display_of(evaluated.model);
    auto marks = marks::marks_now(evaluated.model, evaluated.plan, evaluated.bodies);
    std::erase_if(marks, [&](const auto &one) {
        return !one.stands() || std::find(sheet.parts.begin(), sheet.parts.end(), marks::part_of(evaluated.model, one.mark.face)) == sheet.parts.end();
    });
    if (!sheet.frames.empty() || std::any_of(marks.begin(), marks.end(), [](const auto &one) { return !one.mark.datum.empty(); }))
        laid.notes.push_back(note_on(page, "Geometric tolerances and datums: ASME Y14.5-2018"));
    if (std::any_of(marks.begin(), marks.end(), [](const auto &one) { return one.mark.machined(); }))
        laid.notes.push_back(note_on(page, "Finish symbols: ISO 1302:2002, Ra in \u00B5m"));
    const auto add = [&](LaidSymbol symbol) {
        take(page.room, symbol);
        laid.all.push_back(std::move(symbol));
    };
    for (const auto &frame : sheet.frames) {
        auto now = frame_now(evaluated, frame);
        const auto view = std::find_if(page.views.begin(), page.views.end(), [&](const Flat &one) { return one.kind == frame.view; });
        const auto places = view == page.views.end() || !now.face.stands() ? std::vector<Touch>{} : touches(evaluated, *view, now.face.body, now.face.numbers);
        if (now.message.empty() && places.empty())
            now.message = "This view does not show the face from the side any more";
        if (right_only && !now.message.empty())
            continue;
        auto symbol = frame_at(frame, now.form.form, display, places);
        symbol.message = std::move(now.message);
        symbol.missing = std::move(now.missing);
        add(std::move(symbol));
    }
    std::vector<std::vector<Spot>> spots;
    for (const auto &one : marks) {
        spots.push_back(spots_of(evaluated, page, one));
        if (spots.back().empty())
            laid.not_shown.push_back(one.mark.id);
    }
    const auto place = [&](std::size_t i, std::optional<LaidSymbol> symbol) {
        if (!symbol)
            return;
        symbol->id = marks[i].mark.id;
        if (symbol->kind == Kind::finish)
            symbol->finish = marks[i].mark.finish;
        add(std::move(*symbol));
    };
    for (std::size_t i = 0; i < marks.size(); ++i)
        if (const auto &letter = marks[i].mark.datum; !letter.empty())
            place(i, search(spots[i], page.room, 1, [&](const Touch &touch, const Point2 &, double length) { return datum_at(touch, length, letter); }));
    for (std::size_t i = 0; i < marks.size(); ++i)
        if (marks[i].mark.machined())
            place(i, finish_of(spots[i], page.room, marks::finish_text(marks[i].mark.finish)));
    return laid;
}

bool find_place(GeometricTolerance &frame, const Evaluated &evaluated, Page &page) {
    const auto now = marks::face_now(evaluated.plan, evaluated.bodies, frame.face);
    const auto form = form_of(evaluated, now);
    auto spots = form ? spots_of(evaluated, page, now) : std::vector<Spot>{};
    if (!frame.view.empty())
        std::erase_if(spots, [&](const Spot &spot) { return spot.view != frame.view; });
    if (spots.empty())
        return false;
    const auto display = display_of(evaluated.model);
    const double width = width_of(frame, form->form, display);
    frame.view = spots.front().view;
    frame.x = page.room.border.x;
    frame.y = page.room.border.y + page.room.border.height;
    const auto found = search(spots, page.room, TURNS, [&](const Touch &touch, const Point2 &way, double length) {
        const auto bend = plus(touch.at, way, length);
        LaidSymbol symbol;
        symbol.rect = {.x = way.x >= 0 ? bend.x + SHOULDER : bend.x - SHOULDER - width, .y = bend.y - FRAME_HEIGHT / 2, .width = width, .height = FRAME_HEIGHT};
        return symbol;
    });
    if (found) {
        frame.view = found->view;
        frame.x = found->rect.x;
        frame.y = found->rect.y + FRAME_HEIGHT;
    }
    return true;
}

json::Array to_json(const std::vector<SymbolText> &texts) {
    json::Array all;
    for (const auto &one : texts)
        all.push_back({json::Object{{"text", text(one.text)}, {"rect", rect_json(one.rect)}, {"height", number(one.height)}}});
    return all;
}

/** What is drawn without its texts. */
static json::Object ink_json(const Ink &ink) {
    json::Array lines, circles, filled;
    for (const auto &[from, to] : ink.lines)
        lines.push_back({numbers_json({from.x, from.y, to.x, to.y})});
    for (const auto &bow : ink.bows)
        circles.push_back({numbers_json({bow.centre.x, bow.centre.y, bow.radius})});
    for (const auto &[a, b, c] : ink.filled)
        filled.push_back({numbers_json({a.x, a.y, b.x, b.y, c.x, c.y})});
    return {{"lines", {std::move(lines)}}, {"circles", {std::move(circles)}}, {"filled", {std::move(filled)}}};
}

json::Value picture_of(const std::string &characteristic) {
    Ink ink;
    draw(ink, characteristic, {});
    return {ink_json(ink)};
}

json::Array to_json(const std::vector<LaidSymbol> &symbols) {
    json::Array all;
    for (const auto &symbol : symbols) {
        json::Object one{{"id", text(symbol.id)},
                         {"kind", text(symbol.kind == Kind::finish ? "finish" : symbol.kind == Kind::datum ? "datum" : "geometric_tolerance")},
                         {"view", text(symbol.view)},
                         {"rect", rect_json(symbol.rect)},
                         {"text", text(symbol.text)},
                         {"state", text(symbol.message.empty() ? "ok" : "lost")},
                         {"message", text(symbol.message)},
                         {"texts", {to_json(symbol.ink.texts)}}};
        one.merge(ink_json(symbol.ink));
        if (symbol.kind == Kind::finish)
            one.emplace("finish", json::Value{symbol.finish});
        if (symbol.kind == Kind::frame)
            one.emplace("characteristic", text(symbol.characteristic));
        if (!symbol.missing.empty())
            one.emplace("missing", text(symbol.missing));
        all.push_back({std::move(one)});
    }
    return all;
}

} // namespace core::drawing
