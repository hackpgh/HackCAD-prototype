#include "core/drawing/title_block.h"

#include "core/drawing/layout.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

const Part *part_named(const Model &model, const std::string &id) {
    const auto found = std::find_if(model.parts.begin(), model.parts.end(), [&](const auto &part) { return part->id == id; });
    return found == model.parts.end() ? nullptr : found->get();
}

/** The names of the parts that the sheet draws, those that are left. */
std::string part_text(const Model &model, const Sheet &sheet) {
    std::string text;
    for (const auto &id : sheet.parts)
        if (const auto *part = part_named(model, id))
            text += (text.empty() ? "" : ", ") + part->name;
    return text;
}

/** The stock of the parts, when they all have the same; empty, not guessed, otherwise (C2). */
std::string material_text(const Model &model, const Sheet &sheet) {
    std::string text;
    for (const auto &id : sheet.parts) {
        const auto *part = part_named(model, id);
        if (!part)
            continue;
        const std::string stock = part->stock ? part->stock->name : std::string();
        if (stock.empty() || (!text.empty() && text != stock))
            return {};
        text = stock;
    }
    return text;
}

/** The general tolerance of a project in these units: ISO 2768-m in mm, ±0.005 in or ±1/32 in in inches; on the template for a shop drawing with that of angles. */
std::string tolerance_text(Units units, bool shop) {
    if (shop) // what a hobby shop holds without special care (R-DRW-010 C1); the values are our own
        return units == Units::mm ? "Unless stated: ±0.1 mm, angles ±0.5°" : "Unless stated: ±0.005 in, angles ±0.5°";
    switch (units) {
    case Units::mm:
        return "ISO 2768-m";
    case Units::inch_decimals:
        return "±0.005 in";
    case Units::inch_fractions:
        return "±1/32 in";
    }
    return {};
}

std::string sheet_text(const Model &model, const Sheet &sheet) {
    const auto found =
        std::find_if(model.sheets.begin(), model.sheets.end(), [&](const auto &one) { return one->id == sheet.id; });
    const auto n = found == model.sheets.end() ? model.sheets.size() + 1
                                               : static_cast<std::size_t>(found - model.sheets.begin()) + 1;
    const auto m = std::max(n, model.sheets.size());
    return "Sheet " + std::to_string(n) + " of " + std::to_string(m);
}

} // namespace

const std::vector<std::string> &title_cell_names() {
    static const std::vector<std::string> names{"part", "material", "scale", "units", "tolerance", "drawnBy", "date", "sheet"};
    return names;
}

std::vector<TitleCell> title_cells(const Model &model, const Sheet &sheet) {
    const std::vector<std::pair<std::string, std::string>> automatic{
        {"Part", part_text(model, sheet)},
        {"Material", material_text(model, sheet)},
        {"Scale", scale_text(sheet.scale)},
        {"Units", model.units == Units::mm ? "mm" : "in"},
        {"General tolerance", tolerance_text(model.units, sheet.layout == "shop")},
        {"Drawn by", sheet.drawn_by},
        {"Date", sheet.changed},
        {"Sheet", sheet_text(model, sheet)},
    };
    std::vector<TitleCell> cells;
    const auto &names = title_cell_names();
    for (std::size_t i = 0; i < names.size(); ++i) {
        const auto typed = sheet.cells.find(names[i]);
        const bool is_typed = typed != sheet.cells.end() && !typed->second.empty();
        cells.push_back({.cell = names[i],
                         .label = automatic[i].first,
                         .text = is_typed ? typed->second : automatic[i].second,
                         .typed = is_typed});
    }
    return cells;
}

} // namespace core::drawing
