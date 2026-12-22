// The title block of a sheet (R-DRW-003 TC-1): each cell from the model, or as the member typed it, and the cells in their order.
#include "core/drawing/sheet.h"
#include "core/drawing/title_block.h"
#include "core/model.h"

#include <memory>
#include <string>
#include <vector>

#include <gtest/gtest.h>

namespace {

using core::drawing::Sheet;
using core::drawing::TitleCell;

std::shared_ptr<const core::Part> part(const std::string &id, const std::string &name, const std::string &stock = {}) {
    auto made = std::make_shared<core::Part>();
    made->id = id;
    made->name = name;
    if (!stock.empty()) {
        auto source = std::make_shared<core::Source>();
        source->id = "stock-" + id;
        source->name = stock;
        made->stock = source;
    }
    return made;
}

/** Table top, 3/4 in MDF, drawn by Sam at 1:4 on the first of two sheets. */
struct Shop {
    core::Model model;
    Sheet sheet;
    Shop() {
        model.units = core::Units::inch_fractions;
        model.parts.push_back(part("part-1", "Table top", "3/4 in MDF"));
        sheet.id = "sheet-1";
        sheet.parts = {"part-1"};
        sheet.scale = 0.25;
        sheet.drawn_by = "Sam";
        sheet.changed = "2026-12-01";
        model.sheets.push_back(std::make_shared<const Sheet>(sheet));
        Sheet second;
        second.id = "sheet-2";
        model.sheets.push_back(std::make_shared<const Sheet>(second));
    }
};

const TitleCell &cell(const std::vector<TitleCell> &cells, const std::string &name) {
    for (const auto &one : cells)
        if (one.cell == name)
            return one;
    ADD_FAILURE() << "no cell " << name;
    static const TitleCell none;
    return none;
}

} // namespace

TEST(title_block, names_the_cells_in_their_order) {
    const std::vector<std::string> expected{"part", "material", "scale", "units", "tolerance", "drawnBy", "date", "sheet"};
    EXPECT_EQ(core::drawing::title_cell_names(), expected);
    const Shop shop;
    const auto cells = core::drawing::title_cells(shop.model, shop.sheet);
    ASSERT_EQ(cells.size(), expected.size());
    for (std::size_t i = 0; i < cells.size(); ++i)
        EXPECT_EQ(cells[i].cell, expected[i]);
}

// R-DRW-003 TC-1 C1: every cell filled from the model.
TEST(title_block, fills_each_cell_from_the_model) {
    const Shop shop;
    const auto cells = core::drawing::title_cells(shop.model, shop.sheet);
    EXPECT_EQ(cell(cells, "part").text, "Table top");
    EXPECT_EQ(cell(cells, "part").label, "Part");
    EXPECT_EQ(cell(cells, "material").text, "3/4 in MDF");
    EXPECT_EQ(cell(cells, "scale").text, "1:4");
    EXPECT_EQ(cell(cells, "units").text, "in");
    EXPECT_EQ(cell(cells, "tolerance").label, "General tolerance");
    EXPECT_EQ(cell(cells, "tolerance").text, "±1/32 in");
    EXPECT_EQ(cell(cells, "drawnBy").text, "Sam");
    EXPECT_EQ(cell(cells, "date").text, "2026-12-01");
    EXPECT_EQ(cell(cells, "sheet").text, "Sheet 1 of 2");
    for (const auto &one : cells)
        EXPECT_FALSE(one.typed) << one.cell;
}

// R-DRW-003 TC-1 C2, C3: a typed cell stays when the part is renamed; cleared, it reads the model again.
TEST(title_block, a_typed_cell_stays_until_it_is_cleared) {
    Shop shop;
    shop.sheet.cells["material"] = "MDF, sealed";
    shop.model.parts[0] = part("part-1", "Router top", "3/4 in MDF");
    auto cells = core::drawing::title_cells(shop.model, shop.sheet);
    EXPECT_EQ(cell(cells, "part").text, "Router top");
    EXPECT_FALSE(cell(cells, "part").typed);
    EXPECT_EQ(cell(cells, "material").text, "MDF, sealed");
    EXPECT_TRUE(cell(cells, "material").typed);

    shop.sheet.cells["material"] = "";
    cells = core::drawing::title_cells(shop.model, shop.sheet);
    EXPECT_EQ(cell(cells, "material").text, "3/4 in MDF");
    EXPECT_FALSE(cell(cells, "material").typed);
}

// R-DRW-003 TC-1 C2: a part without stock has an empty material cell; parts of different stock are not guessed.
TEST(title_block, material_is_empty_without_one_stock) {
    Shop shop;
    shop.model.parts[0] = part("part-1", "Table top");
    EXPECT_EQ(cell(core::drawing::title_cells(shop.model, shop.sheet), "material").text, "");

    shop.model.parts[0] = part("part-1", "Table top", "3/4 in MDF");
    shop.model.parts.push_back(part("part-2", "Leg", "oak"));
    shop.sheet.parts = {"part-1", "part-2"};
    auto cells = core::drawing::title_cells(shop.model, shop.sheet);
    EXPECT_EQ(cell(cells, "material").text, "");
    EXPECT_EQ(cell(cells, "part").text, "Table top, Leg");

    shop.model.parts[1] = part("part-2", "Leg", "3/4 in MDF");
    EXPECT_EQ(cell(core::drawing::title_cells(shop.model, shop.sheet), "material").text, "3/4 in MDF");
}

// A part that was deleted stays on the sheet by its ID and is left out of the cells.
TEST(title_block, a_deleted_part_is_left_out) {
    Shop shop;
    shop.sheet.parts = {"part-9", "part-1"};
    const auto cells = core::drawing::title_cells(shop.model, shop.sheet);
    EXPECT_EQ(cell(cells, "part").text, "Table top");
    EXPECT_EQ(cell(cells, "material").text, "3/4 in MDF");
}

TEST(title_block, tolerance_and_units_follow_the_project_units) {
    Shop shop;
    shop.model.units = core::Units::mm;
    auto cells = core::drawing::title_cells(shop.model, shop.sheet);
    EXPECT_EQ(cell(cells, "units").text, "mm");
    EXPECT_EQ(cell(cells, "tolerance").text, "ISO 2768-m");
    shop.model.units = core::Units::inch_decimals;
    cells = core::drawing::title_cells(shop.model, shop.sheet);
    EXPECT_EQ(cell(cells, "units").text, "in");
    EXPECT_EQ(cell(cells, "tolerance").text, "±0.005 in");
}

TEST(title_block, the_sheet_number_follows_the_place_among_the_sheets) {
    Shop shop;
    Sheet second;
    second.id = "sheet-2";
    EXPECT_EQ(cell(core::drawing::title_cells(shop.model, second), "sheet").text, "Sheet 2 of 2");
    Sheet unknown;
    unknown.id = "sheet-7"; // not in the model yet: it would be the next
    EXPECT_EQ(cell(core::drawing::title_cells(shop.model, unknown), "sheet").text, "Sheet 3 of 3");
}
