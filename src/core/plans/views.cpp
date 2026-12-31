#include "core/assembly/test_fit.h"
#include "core/drawing/shown.h"
#include "core/plans/choice.h"
#include "core/plans/drawings.h"
#include "core/plans/plans.h"
#include "core/plans/templates.h"
#include "core/stock/library.h"
#include "core/turning/turning.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace plans {
namespace {

using core::Model;
using core::drawing::number;
using Stop = std::function<bool()>;

constexpr double ROW = 5.6, AROUND = 45; ///< The height of a row of the cut list, and what the margins, heading and names of the columns take (mm).

json::Value text(const std::string &value) { return core::drawing::text(value); }
json::Value whole(std::size_t value) { return {static_cast<double>(value)}; }
json::Value stopped() { return {json::Object{{"stopped", {true}}}}; }

/** A row of the printed cut list. */
struct TableRow {
    std::vector<std::string> cells;
    bool heading = false;
};

std::vector<TableRow> cut_rows(const Model &model, const stock::Pieces &pieces) {
    std::vector<TableRow> rows;
    for (const auto &group : stock::grouped(pieces.all)) {
        rows.push_back({.cells = {group.stock ? group.stock->name : "No stock chosen"}, .heading = true});
        for (const auto &row : group.rows) {
            const auto shown = [&](double side) { return stock::length_text(side, model.units); };
            rows.push_back({.cells = {row.name, std::to_string(row.count), shown(row.size.thickness), shown(row.size.width), shown(row.size.length), row.grain ? "along the length" : "none", row.note}});
        }
    }
    if (!pieces.other.empty())
        rows.push_back({.cells = {"Made another way, not listed: " + joined(pieces.other)}});
    if (!pieces.unfinished.empty())
        rows.push_back({.cells = {"Cannot be computed, not listed: " + joined(pieces.unfinished)}});
    if (!pieces.not_placed.empty())
        rows.push_back({.cells = {"Not placed in Assembly, not listed: " + joined(pieces.not_placed)}});
    return rows;
}

/** Everything that the pages are made from, and how many pages each sheet takes. */
struct Set {
    Choice choice;
    std::vector<Sheet> sheets;
    std::vector<std::size_t> pages;    ///< Of each sheet.
    std::vector<std::string> problems; ///< Why a sheet has no pages.
    std::vector<Part> parts;
    std::vector<Joinery> joints;
    std::vector<TableRow> rows;
    std::vector<std::string> unfinished; ///< The names of the parts that have no shape, and so no page.
    std::vector<std::string> not_placed; ///< The names of the parts that are drawn but stand nowhere in the assembly: they have no page either.
    std::size_t rows_each = 1;
    json::Value layout;
    std::vector<std::pair<std::size_t, std::size_t>> layout_sheets; ///< The stock in `layout` and the sheet in it.
    std::vector<std::optional<Tiles>> tiles;                        ///< Of each part; nothing without a template or with a turned one.
    std::vector<json::Value> turned;                                ///< The turning template of each part, null without one.
};

std::size_t pages_in(const json::Value &made) {
    const auto *pages = made.member("pages");
    return pages ? pages->as<json::Array>()->size() : 0;
}

/** Works out the templates; false when it was stopped. */
bool find_templates(Set &set, const Model &model, const Stop &stop) {
    const auto turning = turning::apart_views().front().read;
    for (const auto &part : set.parts) {
        set.tiles.emplace_back();
        set.turned.emplace_back();
        if (stop())
            return false;
        if (part.turned)
            set.turned.back() = turning(model, {json::Object{{"body", {part.bodies.front()}}, {"paper", {set.choice.paper}}}}, stop);
        else if (const auto side = curved_side(part))
            set.tiles.back() = tiles_of(part, *side, set.choice.paper);
    }
    return true;
}

void find_layout(Set &set, const Model &model, const Stop &stop) {
    for (const auto &view : stock::cut_list_apart_views())
        if (std::string_view(view.name) == "sheet_layout")
            set.layout = view.read(model, {json::Object{}}, stop);
    if (const auto *stocks = set.layout.member("stocks"))
        for (std::size_t i = 0; i < stocks->as<json::Array>()->size(); ++i)
            for (std::size_t j = 0; j < (*stocks->as<json::Array>())[i].member("sheets")->as<json::Array>()->size(); ++j)
                set.layout_sheets.emplace_back(i, j);
}

std::size_t part_of(const Set &set, const Sheet &sheet) {
    return static_cast<std::size_t>(std::ranges::find_if(set.parts, [&](const Part &one) { return one.bodies == sheet.bodies; }) - set.parts.begin());
}

std::size_t pages_of(const Set &set, const Sheet &sheet) {
    if (sheet.kind == "joinery")
        return (set.joints.size() + JOINTS_ON_A_PAGE - 1) / JOINTS_ON_A_PAGE;
    if (sheet.kind == "cut_list")
        return (set.rows.size() + set.rows_each - 1) / set.rows_each;
    if (sheet.kind == "sheet_layout")
        return set.layout_sheets.size();
    if (sheet.kind == "template") {
        const auto part = part_of(set, sheet);
        return set.tiles[part] ? set.tiles[part]->tiles.size() : pages_in(set.turned[part]);
    }
    return 1;
}

std::string title_of(const Set &set, const Sheet &sheet) {
    static const std::map<std::string, std::string, std::less<>> names{
        {"overall", "Overall"}, {"exploded", "Exploded"}, {"joinery", "Joinery details"}, {"cut_list", "Cut list"}, {"sheet_layout", "Sheet layout"}};
    if (const auto name = names.find(sheet.kind); name != names.end())
        return name->second;
    return set.parts[part_of(set, sheet)].names.front() + (sheet.kind == "template" ? " 1:1" : "");
}

/** What there is to print, in the order of C1; nothing when it was stopped. */
std::optional<Set> set_of(const Model &model, const assembly::Scene &scene, const Choice &choice, const Stop &stop) {
    Set set;
    set.choice = choice;
    auto parts = parts_of(model, stop);
    if (!parts)
        return std::nullopt;
    set.parts = std::move(*parts);
    set.joints = kinds_of_joints(scene);
    auto pieces = stock::pieces_of(model);
    set.rows = cut_rows(model, pieces);
    set.unfinished = std::move(pieces.unfinished);
    set.not_placed = std::move(pieces.not_placed);
    set.rows_each = static_cast<std::size_t>((core::drawing::paper_of(choice.paper, true)->y - AROUND) / ROW);
    find_layout(set, model, stop);
    if (stop() || !find_templates(set, model, stop))
        return std::nullopt;
    set.sheets = {{.kind = "overall"}, {.kind = "exploded"}};
    for (const auto &part : set.parts)
        set.sheets.push_back({.kind = "part", .bodies = part.bodies});
    if (!set.joints.empty())
        set.sheets.push_back({.kind = "joinery"});
    if (!set.rows.empty())
        set.sheets.push_back({.kind = "cut_list"});
    if (!set.layout_sheets.empty())
        set.sheets.push_back({.kind = "sheet_layout"});
    for (std::size_t i = 0; i < set.parts.size(); ++i)
        if (set.tiles[i] || set.parts[i].turned)
            set.sheets.push_back({.kind = "template", .bodies = set.parts[i].bodies});
    arrange(set.sheets, choice);
    for (const auto &sheet : set.sheets) {
        set.pages.push_back(pages_of(set, sheet));
        const auto *problem = sheet.kind == "template" ? set.turned[part_of(set, sheet)].member("problem") : nullptr;
        set.problems.push_back(problem ? *problem->as<std::string>() : std::string());
    }
    return set;
}

json::Value sheets_json(const Set &set) {
    json::Array sheets;
    for (std::size_t i = 0; i < set.sheets.size(); ++i) {
        const auto &sheet = set.sheets[i];
        json::Object one{{"key", text(sheet.key())}, {"kind", text(sheet.kind)}, {"title", text(title_of(set, sheet))}, {"pages", whole(set.pages[i])}, {"chosen", {sheet.chosen}}};
        if (!sheet.bodies.empty())
            one.emplace("count", whole(set.parts[part_of(set, sheet)].count));
        if (!set.problems[i].empty())
            one.emplace("problem", text(set.problems[i]));
        sheets.push_back({std::move(one)});
    }
    return {std::move(sheets)};
}

/** Draws the chosen pages one after the other. */
class Drawer {
  public:
    Drawer(const Set &set, const Work &work, std::string project) : set_(set), work_(work), project_(std::move(project)) {
        for (std::size_t i = 0; i < set.sheets.size(); ++i) {
            first_.push_back(all_ + 1);
            all_ += set.sheets[i].chosen ? set.pages[i] : 0;
        }
    }

    /** False when it was stopped. */
    bool draw() {
        for (std::size_t i = 0; i < set_.sheets.size(); ++i)
            for (std::size_t page = 0; set_.sheets[i].chosen && page < set_.pages[i]; ++page) {
                if (work_.stop() || !add(i, page))
                    return false;
            }
        return true;
    }

    json::Array take() { return std::move(pages_); }

  private:
    /** A page of a sheet; false when it was stopped. */
    bool add(std::size_t sheet, std::size_t page) {
        const auto &kind = set_.sheets[sheet].kind;
        if (kind == "overall") {
            put(sheet, page, overall(work_), "All parts", 1);
        } else if (kind == "exploded") {
            const auto drawing = exploded(work_);
            if (!drawing)
                return false;
            put(sheet, page, *drawing, "All parts", 1);
        } else if (kind == "part") {
            const auto &part = set_.parts[part_of(set_, set_.sheets[sheet])];
            put(sheet, page, part_drawing(work_, part, reference(sheet)), part.stock ? part.stock->name : "No stock chosen", part.count);
        } else if (kind == "joinery") {
            put(sheet, page, joinery(work_, set_.joints, page * JOINTS_ON_A_PAGE), "", 0);
        } else if (kind == "cut_list") {
            put(sheet, page, "table", table(page));
        } else if (kind == "sheet_layout") {
            const auto [stock, which] = set_.layout_sheets[page];
            put(sheet, page, "layout", {{"stock", whole(stock)}, {"index", whole(which)}, {"paper", core::drawing::paper_json(*core::drawing::paper_of(set_.choice.paper, false))}});
        } else {
            const auto part = part_of(set_, set_.sheets[sheet]);
            if (const auto &tiles = set_.tiles[part]) {
                std::vector<std::size_t> numbers;
                for (std::size_t i = 0; i < tiles->tiles.size(); ++i)
                    numbers.push_back(first_[sheet] + i);
                put(sheet, page, "tile", tile_page(set_.parts[part], *tiles, page, numbers, all_, work_.model.units).bare(clip_of(*tiles)));
            } else {
                put(sheet, page, "turning", {{"body", text(set_.parts[part].bodies.front())}, {"index", whole(page)}, {"paper", *set_.turned[part].member("paper")}});
            }
        }
        return true;
    }

    void put(std::size_t sheet, std::size_t page, const char *form, json::Object content) {
        const auto which = first_[sheet] + page;
        content.insert_or_assign("key", text(set_.sheets[sheet].key()));
        content.insert_or_assign("title", text(title_of(set_, set_.sheets[sheet])));
        content.insert_or_assign("form", text(form));
        content.insert_or_assign("sheet", whole(which));
        content.insert_or_assign("of", whole(all_));
        pages_.push_back({std::move(content)});
    }

    void put(std::size_t sheet, std::size_t page, const Drawing &drawing, const std::string &material, std::size_t count) {
        const auto which = first_[sheet] + page;
        const bool metric = work_.model.units == core::Units::mm;
        const auto &kind = set_.sheets[sheet].kind;
        const std::vector<core::drawing::TitleCell> cells{
            {.cell = "part", .label = "Part", .text = title_of(set_, set_.sheets[sheet])},
            {.cell = "material", .label = "Material", .text = material},
            {.cell = "scale", .label = "Scale", .text = drawing.scale > 0 ? core::drawing::scale_text(drawing.scale) : "As shown"},
            {.cell = "units", .label = "Units", .text = metric ? "mm" : "in"},
            {.cell = "project", .label = "Project", .text = project_},
            {.cell = "quantity", .label = "Quantity", .text = count > 0 ? std::to_string(count) : ""},
            {.cell = "projection", .label = "Projection", .text = kind == "overall" || kind == "part" ? (metric ? "First angle" : "Third angle") : ""},
            {.cell = "sheet", .label = "Sheet", .text = "Sheet " + std::to_string(which) + " of " + std::to_string(all_)},
        };
        put(sheet, page, "drawing", drawing.page.json(cells));
    }

    /** Where the template of a part is (C4). */
    std::string reference(std::size_t sheet) const {
        const auto &bodies = set_.sheets[sheet].bodies;
        for (std::size_t i = 0; i < set_.sheets.size(); ++i) {
            const auto &one = set_.sheets[i];
            if (one.kind != "template" || one.bodies != bodies || set_.pages[i] == 0)
                continue;
            if (!one.chosen)
                return "1:1 template: not in these plans, tick it in Plan set";
            const auto from = first_[i], to = from + set_.pages[i] - 1;
            return from == to ? "1:1 template: sheet " + std::to_string(from) : "1:1 template: sheets " + std::to_string(from) + (to == from + 1 ? " and " : " to ") + std::to_string(to);
        }
        return {};
    }

    json::Object table(std::size_t page) const {
        json::Array heads, shares, rows;
        for (const char *head : {"Part", "Qty", "Thickness", "Width", "Length", "Grain", "Notes"})
            heads.push_back(text(head));
        for (const double share : {0.27, 0.06, 0.11, 0.11, 0.11, 0.17, 0.17})
            shares.push_back(number(share));
        for (std::size_t i = page * set_.rows_each; i < std::min(set_.rows.size(), (page + 1) * set_.rows_each); ++i) {
            json::Array cells;
            for (const auto &cell : set_.rows[i].cells)
                cells.push_back(text(cell));
            rows.push_back({json::Object{{"cells", {std::move(cells)}}, {"heading", {set_.rows[i].heading}}}});
        }
        return {{"paper", core::drawing::paper_json(*core::drawing::paper_of(set_.choice.paper, true))}, {"heads", {std::move(heads)}}, {"shares", {std::move(shares)}}, {"rows", {std::move(rows)}}};
    }

    const Set &set_;
    const Work &work_;
    std::string project_;
    std::vector<std::size_t> first_; ///< The number of the first page of each sheet.
    std::size_t all_ = 0;
    json::Array pages_;
};

/** `view:plan_set` in the schema. */
json::Value read_plan_set(const Model &model, const json::Value &args, const Stop &stop) {
    auto choice = choice_of(model);
    if (const auto *given = args.member("choice")) {
        Model wanted = model;
        wanted.plan_set = std::make_shared<const json::Object>(*given->as<json::Object>());
        choice = choice_of(wanted);
    }
    const auto scene = assembly::scene_of(model, stop);
    const auto results = core::drawing::evaluated(model, stop);
    if (!scene || !results)
        return stopped();
    json::Object result{{"paper", text(choice.paper)}, {"places", whole(0)}, {"sheets", {json::Array{}}}, {"pages", {json::Array{}}}};
    if (std::ranges::all_of(scene->items, not_made)) {
        result.emplace("problem", text("Make a part first"));
        return {std::move(result)};
    }
    const auto places = assembly::places_of(*scene, model.units, stop);
    const auto set = places ? set_of(model, *scene, choice, stop) : std::nullopt;
    if (!set)
        return stopped();
    result.insert_or_assign("places", whole(places->size()));
    result.insert_or_assign("sheets", sheets_json(*set));
    for (const auto &[key, left_out] : {std::pair("unfinished", &set->unfinished), std::pair("notPlaced", &set->not_placed)}) {
        json::Array names;
        for (const auto &name : *left_out)
            names.push_back(text(name));
        if (!names.empty())
            result.emplace(key, json::Value{std::move(names)});
    }
    if (const auto *counted = args.member("counted"); counted && *counted->as<bool>())
        return {std::move(result)};
    const auto *project = args.member("project");
    const Work work{.model = model, .scene = *scene, .results = *results, .size = choice.paper, .stop = stop};
    Drawer drawer(*set, work, project ? *project->as<std::string>() : std::string());
    if (!drawer.draw())
        return stopped();
    result.insert_or_assign("pages", json::Value{drawer.take()});
    if (!set->layout_sheets.empty())
        result.emplace("layout", set->layout);
    json::Object turned;
    for (std::size_t i = 0; i < set->parts.size(); ++i)
        if (pages_in(set->turned[i]) > 0)
            turned.emplace(set->parts[i].bodies.front(), set->turned[i]);
    result.emplace("turned", json::Value{std::move(turned)});
    return {std::move(result)};
}

} // namespace

std::vector<core::Command> commands() { return {{"set_plan_set", &set_plan_set}}; }

std::vector<core::NamedView> views() {
    return {{"plan_set", [](const core::Session &session, const json::Value &args) { return read_plan_set(*session.document().snapshot(), args, [] { return false; }); }}};
}

std::vector<core::ApartView> apart_views() { return {{"plan_set", &read_plan_set}}; }

} // namespace plans
