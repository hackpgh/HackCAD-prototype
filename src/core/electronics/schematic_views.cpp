#include "core/electronics/boards.h"
#include "core/electronics/placed.h"
#include "core/electronics/schematic.h"
#include "core/library/part.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using namespace schematic;

/** The symbol the library names for a part. The copy a project keeps may be older than the symbols. */
std::string symbol_of(const Model &model, const std::string &id) {
    if (const auto kept = electronic_part(model, id); kept && !kept->electronic->symbol.empty())
        return kept->electronic->symbol;
    const auto *built_in = library::find_part(library::builtin_library(), id);
    return built_in && built_in->electronic ? built_in->electronic->symbol : std::string();
}

json::Value number(int value) { return {double(value)}; }
json::Value point(At at) { return {json::Array{number(at.x), number(at.y)}}; }
json::Value edges(const Box &box) { return {json::Array{number(box.left), number(box.top), number(box.right), number(box.bottom)}}; }

template <typename Item, typename Shown> json::Value list_of(const std::vector<Item> &items, Shown shown) {
    json::Array all;
    all.reserve(items.size());
    for (const auto &item : items)
        all.push_back(shown(item));
    return {std::move(all)};
}

const char *word_for(Way way) { return way == Way::right ? "right" : way == Way::down ? "down" : way == Way::left ? "left" : "up"; }

json::Value shown_stroke(const Stroke &stroke) {
    json::Object one{{"kind", {std::string(stroke.kind == Stroke::Kind::line ? "line" : stroke.kind == Stroke::Kind::area ? "area" : "circle")}},
                     {"points", list_of(stroke.points, point)}};
    if (stroke.kind == Stroke::Kind::circle)
        one["radius"] = number(stroke.radius);
    if (stroke.dashed)
        one["dashed"] = {true};
    return {std::move(one)};
}

json::Value shown_text(const Text &text) { return {json::Object{{"text", {text.text}}, {"kind", {text.kind}}, {"box", edges(text.box)}}}; }

json::Value shown_pin(const DrawnPin &pin) {
    return {json::Object{{"number", {pin.number}}, {"name", {pin.name}}, {"at", point(pin.at)}, {"way", {std::string(word_for(pin.way))}}, {"net", {pin.net}}}};
}

json::Value shown_part(const DrawnPart &part) {
    return {json::Object{{"part", {part.designator}},
                         {"value", {part.value}},
                         {"library", {part.library}},
                         {"symbol", {part.symbol}},
                         {"body", edges(part.body)},
                         {"area", edges(part.area)},
                         {"pins", list_of(part.pins, shown_pin)},
                         {"strokes", list_of(part.strokes, shown_stroke)},
                         {"texts", list_of(part.texts, shown_text)}}};
}

json::Value shown_label(const NetLabel &label) {
    return {json::Object{{"pin", {label.pin}}, {"style", {label.style}}, {"text", {label.text}}, {"box", edges(label.box)}, {"strokes", list_of(label.strokes, shown_stroke)}}};
}

json::Value shown_net(const DrawnNet &net) {
    return {json::Object{{"id", {net.id}},
                         {"shown", {net.shown}},
                         {"role", {net.role}},
                         {"style", {std::string(net.by_lines ? "lines" : "labels")}},
                         {"lines", list_of(net.lines, [](const Stroke &line) { return list_of(line.points, point); })},
                         {"dots", list_of(net.dots, point)},
                         {"labels", list_of(net.labels, shown_label)},
                         {"captions", list_of(net.captions, shown_text)}}};
}

json::Value read_schematic(const Model &model, const json::Value & /*args*/, const std::function<bool()> &stop) {
    const auto drawing = model.netlist ? draw(*model.netlist, [&](const Part &part) { return symbol_of(model, part.library); }, stop) : Drawing{};
    return {json::Object{{"parts", list_of(drawing.parts, shown_part)},
                         {"nets", list_of(drawing.nets, shown_net)},
                         {"order", list_of(drawing.order, [](const std::string &part) { return json::Value{part}; })},
                         {"bounds", edges(drawing.bounds)},
                         {"problem", {drawing.problem}}}};
}

} // namespace

std::vector<NamedView> schematic_views() {
    return {{"schematic", [](const Session &session, const json::Value &args) { return read_schematic(*session.document().snapshot(), args, {}); }}};
}

std::vector<ApartView> schematic_apart_views() { return {{"schematic", &read_schematic}}; }

} // namespace core::electronics
