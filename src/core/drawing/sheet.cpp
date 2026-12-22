#include "core/drawing/sheet.h"

#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace core::drawing {
namespace {

std::string text_of(const json::Value &value, std::string_view name) {
    const auto *found = value.member(name);
    const auto *text = found ? found->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

double number_of(const json::Value &value, std::string_view name, double otherwise) {
    const auto *found = value.member(name);
    const auto *number = found ? found->as<double>() : nullptr;
    return number ? *number : otherwise;
}

bool yes(const json::Value &value, std::string_view name, bool otherwise) {
    const auto *found = value.member(name);
    const auto *flag = found ? found->as<bool>() : nullptr;
    return flag ? *flag : otherwise;
}

/** The fields of an object that are not known. */
json::Object others(const json::Value &value, std::initializer_list<std::string_view> known) {
    json::Object rest;
    if (const auto *object = value.as<json::Object>())
        for (const auto &[name, field] : *object) {
            bool listed = false;
            for (const auto one : known)
                listed = listed || one == name;
            if (!listed)
                rest.emplace(name, field);
        }
    return rest;
}

/** Known fields over the unknown ones. */
json::Value joined(const json::Object &unknown, json::Object known) {
    for (const auto &[name, field] : unknown)
        known.emplace(name, field);
    return {std::move(known)};
}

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
    if (const auto *cells = value.member("cells"); cells && cells->as<json::Object>())
        for (const auto &[cell, typed] : *cells->as<json::Object>())
            if (const auto *text = typed.as<std::string>())
                sheet.cells.emplace(cell, *text);
    sheet.unknown = others(value, {"id", "name", "size", "portrait", "projection", "layout", "parts", "scale", "views", "drawnBy",
                                   "changed", "cells"});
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
