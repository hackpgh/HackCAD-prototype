#include "core/drawing/sheet.h"

#include "core/json_fields.h"

#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace core::drawing {
namespace {

using json_fields::joined;
using json_fields::number_of;
using json_fields::others;
using json_fields::text_of;
using json_fields::yes;

json::Value view_json(const SheetView &view) {
    json::Object known{{"kind", {view.kind}}, {"x", {view.x}}, {"y", {view.y}}, {"hidden", {view.hidden}}};
    if (view.scale > 0)
        known.emplace("scale", json::Value{view.scale});
    if (view.smooth)
        known.emplace("smooth", json::Value{true});
    if (view.refs)
        known.emplace("refs", json::Value{true});
    if (view.free)
        known.emplace("free", json::Value{true});
    return joined(view.unknown, std::move(known));
}

} // namespace

json::Value to_json(const Sheet &sheet) {
    json::Array parts, views;
    for (const auto &part : sheet.parts)
        parts.push_back({part});
    for (const auto &view : sheet.views)
        views.push_back(view_json(view));
    json::Object known{{"id", {sheet.id}},
                       {"name", {sheet.name}},
                       {"size", {sheet.size}},
                       {"portrait", {sheet.portrait}},
                       {"projection", {sheet.projection}},
                       {"layout", {sheet.layout}},
                       {"parts", {std::move(parts)}},
                       {"scale", {sheet.scale}},
                       {"views", {std::move(views)}},
                       {"drawnBy", {sheet.drawn_by}},
                       {"changed", {sheet.changed}}};
    if (!sheet.dimensions.empty()) {
        json::Array dimensions;
        for (const auto &dimension : sheet.dimensions)
            dimensions.push_back(to_json(dimension));
        known.emplace("dimensions", json::Value{std::move(dimensions)});
    }
    if (!sheet.cells.empty()) {
        json::Object cells;
        for (const auto &[cell, typed] : sheet.cells)
            cells.emplace(cell, json::Value{typed});
        known.emplace("cells", json::Value{std::move(cells)});
    }
    return joined(sheet.unknown, std::move(known));
}

Sheet sheet_of(const json::Value &value) {
    Sheet sheet;
    sheet.id = text_of(value, "id");
    sheet.name = text_of(value, "name");
    sheet.size = text_of(value, "size");
    sheet.portrait = yes(value, "portrait", false);
    sheet.projection = text_of(value, "projection");
    sheet.layout = text_of(value, "layout");
    sheet.scale = number_of(value, "scale", 1);
    sheet.drawn_by = text_of(value, "drawnBy");
    sheet.changed = text_of(value, "changed");
    if (const auto *parts = value.member("parts"); parts && parts->as<json::Array>())
        for (const auto &part : *parts->as<json::Array>())
            if (const auto *id = part.as<std::string>())
                sheet.parts.push_back(*id);
    if (const auto *views = value.member("views"); views && views->as<json::Array>())
        for (const auto &one : *views->as<json::Array>())
            sheet.views.push_back({.kind = text_of(one, "kind"),
                                   .x = number_of(one, "x", 0),
                                   .y = number_of(one, "y", 0),
                                   .scale = number_of(one, "scale", 0),
                                   .hidden = yes(one, "hidden", true),
                                   .smooth = yes(one, "smooth", false),
                                   .refs = yes(one, "refs", false),
                                   .free = yes(one, "free", false),
                                   .unknown = others(one, {"kind", "x", "y", "scale", "hidden", "smooth", "refs", "free"})});
    if (const auto *dimensions = value.member("dimensions"); dimensions && dimensions->as<json::Array>())
        for (const auto &one : *dimensions->as<json::Array>())
            sheet.dimensions.push_back(dimension_of(one));
    if (const auto *cells = value.member("cells"); cells && cells->as<json::Object>())
        for (const auto &[cell, typed] : *cells->as<json::Object>())
            if (const auto *text = typed.as<std::string>())
                sheet.cells.emplace(cell, *text);
    sheet.unknown = others(value, {"id", "name", "size", "portrait", "projection", "layout", "parts", "scale", "views", "drawnBy",
                                   "changed", "cells", "dimensions"});
    return sheet;
}

const SheetView *view_of(const Sheet &sheet, std::string_view kind) {
    for (const auto &view : sheet.views)
        if (view.kind == kind)
            return &view;
    return nullptr;
}

std::optional<Parent> parent_of(const Sheet &sheet, std::string_view kind) {
    const bool has_front = view_of(sheet, "front") != nullptr;
    if (kind == "top" && has_front)
        return Parent{.kind = "front", .shares_x = true};
    if (kind == "bottom")
        return has_front ? Parent{.kind = "front", .shares_x = true} : Parent{.kind = "top", .shares_x = true};
    if (kind == "right" && has_front)
        return Parent{.kind = "front", .shares_x = false};
    return std::nullopt;
}

} // namespace core::drawing
