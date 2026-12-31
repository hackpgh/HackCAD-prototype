/**
 * @file
 * The cut list (R-WOOD-016, A-WOOD-1 P2): the parts that are cut, grouped by what they are made from, equal ones in one row, worked
 * out from the model each time and never kept. The lumber order (lumber_order.h) and the sheet layout (sheet_layout.h) start from
 * its pieces. The project keeps only three settings for all three, which `set_cut_list` changes.
 */
#pragma once

#include "core/commands.h"
#include "core/model.h"
#include "core/queries.h"
#include "core/stock/library.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace stock {

/** What the project says about cutting (`cut_list_settings` in the schema), with what counts when it says nothing. */
struct CutSettings {
    double waste = 20;       ///< Percent that is bought on top (R-WOOD-017 C3); 20 is that of the grade FAS.
    double kerf = 25.4 / 8;  ///< In mm: the widest of the saws that the parts were cut with, else 1/8 in.
    bool keep_grain = true;  ///< Whether a part keeps its grain along that of the sheet (R-WOOD-018 C2).
};
CutSettings settings_of(const core::Model &model);

/** One thing to cut: a body, or one board of a panel glued up from several. */
struct Piece {
    std::string body;
    std::string name;
    std::shared_ptr<const core::Source> stock; ///< Null when none is chosen (R-WOOD-016 C5).
    Sizes size;         ///< After all steps, in mm, tenons included; its length runs along the grain.
    bool grain = false; ///< Whether its stock has one.
    std::string note;   ///< What a joint adds, such as `+1 in tenon, 2 ends` (R-WOOD-007 C3); empty for none.
    std::string part = {};    ///< The part of the project that the body belongs to.
    std::string process = {}; ///< How it is made.
    std::size_t count = 1;    ///< How often it is made, as its part is placed (assembly::Placings).
    bool again = false;       ///< One of several placings after the first, in each_made().
};

/** What is cut, and what is not in the list. */
struct Pieces {
    std::vector<Piece> all;              ///< In history order.
    std::vector<std::string> unfinished; ///< The names of parts that have no shape now.
    std::vector<std::string> other;      ///< The names of parts with a stock that are made in another way, such as by a CNC router, and of those from metal.
    std::vector<std::string> not_placed = {}; ///< The names of those that would be in one of these lists if their part stood in the assembly, each once.
};
Pieces pieces_of(const core::Model &model);

/** The same pieces with each one as often as it is made, one after the other: what is laid on sheets and cut from boards. */
std::vector<Piece> each_made(const std::vector<Piece> &pieces);

/**
 * All that is drawn in the project and made or bought (R-ASM-010 C1, C2), measured in the same way: each separate solid of a body once,
 * a glued-up panel whole, and not counted as they are placed. Parts of the library are left out. One without a shape is there too, without a size, and in `unfinished`.
 */
Pieces drawn_parts(const core::Model &model, const std::function<bool()> &stop);

/** Whether two sizes are one to a member who cuts them. */
bool same_size(const Sizes &a, const Sizes &b);

/** Equal pieces: the same stock, size and grain (R-WOOD-016 C2). */
struct Row {
    std::string name; ///< Of the first.
    std::size_t count = 0;
    std::vector<std::string> bodies; ///< Each once.
    Sizes size;
    bool grain = false;
    std::string note;
};
/** The rows of one stock, the largest first. */
struct Group {
    std::shared_ptr<const core::Source> stock;
    std::vector<Row> rows;
};
/** The groups in the order that the project uses their stocks, the one without a stock last. `rough` gives the sizes to rough out (C4). */
std::vector<Group> grouped(const std::vector<Piece> &pieces, bool rough = false);

/** The list as a CSV file (R-WOOD-016 C6, A-XCH-1): UTF-8, a header, and lines that end with CR LF. */
std::string csv_text(const core::Model &model, bool rough = false);

/** A text that stays the same while nothing changes that a sheet layout depends on (R-WOOD-018 C9). */
std::string layout_key(const Pieces &pieces, const CutSettings &settings);

/** `form` of a stock, as its file has it (library.h). */
std::string form_of(const core::Source &stock);
/** The sizes that count of a stock. */
Sizes values_of(const core::Source &stock);
/** `cut_stock` in the schema: `id`, `name` and `form`. */
json::Value stock_json(const core::Source &stock);
/** `cut_list_settings` in the schema. */
json::Value to_json(const CutSettings &settings, core::Units units);

/** set_cut_list. */
std::vector<core::Command> cut_list_commands();
/** The views `cut_list`, `cut_list_csv`, `lumber_order` and `sheet_layout`. */
std::vector<core::NamedView> cut_list_views();
std::vector<core::ApartView> cut_list_apart_views();

} // namespace stock
