/**
 * @file
 * The stock library (R-WOOD-001, R-MACH-001, A-LIB-1): lumber, sheet goods and metal with the sizes they really have. The built-in ones are in
 * `data/stock`. A space changes them and adds more with files in `stock` of its shared folder, and a member with files in
 * `stock` of their own folder; what is said there again replaces what was said before, in that order, and the sizes before
 * stay known, so that a member can go back to them. Files are only ever read, never run.
 *
 * File: one stock, or `entries` with several that share what is written beside them. A stock has `id`, `name`, `form`
 * (`board`, `sheet` or `rough` for a rough board; of metal `bar`, `plate`, `round`, `square`, `round_tube`, `square_tube` or
 * `angle`), `material`, `sold` (what the shop calls its size), `nominal` and `actual` sizes (`thickness`, `width`, `length`),
 * `grain`, `source` with an optional `link`, and `note`. Sizes are in mm unless `unit` is `in`. A file for a stock that is
 * known needs only its `id` and what is different.
 *
 * Metal has no `length`: a bar is as long as its part. A plate has only a `thickness`. `width` is the outside of a round, square or
 * tube, which is as thick as it is wide, and the leg of an angle, whose `thickness` is that of its metal; a tube has a `wall`
 * too. `alloys` lists what it is sold in; without it the `material` counts, and when that is `Metal` any alloy can be chosen.
 */
#pragma once

#include "core/json.h"
#include "core/model.h"
#include "core/profiles.h"
#include "core/refusal.h"
#include "core/units.h"

#include <chrono>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace stock {

/** The sizes of a stock in mm; 0 for one that is not known. */
struct Sizes {
    double thickness = 0, width = 0, length = 0;
    double wall = 0; ///< Of a tube.
};

/** Whose word counts for a stock. */
enum class Owner { built_in, space, member };

/** A stock that can be bought. */
struct Entry {
    std::string id;
    std::string name;
    std::string form;     ///< As the file has it, see above.
    std::string material;
    std::string sold;     ///< What the shop calls its size, such as `3/4 in`, `2×4` or `4/4`.
    Sizes nominal;        ///< What it is sold as; its length is not used.
    bool grain = false;   ///< Whether the direction it lies in matters.
    Sizes actual;
    std::string source;   ///< Where the sizes come from (A-LIB-1 K4).
    std::string link;     ///< A page with the source; empty for none.
    std::string note;     ///< What a member should know before relying on the sizes; empty for nothing.
    Owner owner = Owner::built_in;
    std::string file = {}; ///< Its name without the folder; empty for a built-in one.
    std::string unit = "mm"; ///< `in` or `mm`: the one that it is sold by.
    std::vector<std::string> alloys = {}; ///< Of a metal: those that its source names; empty when nobody said.
    std::optional<Sizes> below = {}; ///< The sizes of the library below, which a space or member replaced; nothing when there are none.
};

/** The stocks, and what was wrong with the files. */
struct Library {
    std::vector<Entry> entries; ///< The built-in ones first, then new ones in the order of their files.
    std::vector<core::FaultyFile> faulty;
    /** The space folder: `none`, `reached`, `offline` while a copy serves, or `waiting` when it was not tried. */
    std::string state = "none";
    std::string refused = {}; ///< Why this member cannot change the stocks of the space; empty when they can.
};

/** What was read from a space folder. */
struct SpaceFiles {
    std::vector<core::ProfileFile> files;
    std::string refused = {}; ///< As in Library.
};

/** Reads the stocks of a space folder; nothing when it is not there. */
using ReadSpace = std::function<std::optional<SpaceFiles>(const std::string &space_folder)>;

/** The real ReadSpace. */
std::optional<SpaceFiles> read_space(const std::string &space_folder);

/** Where the stocks are read; folders in UTF-8, empty for none. */
struct Reading {
    std::string space = {}, member = {};
    std::string cache = {}; ///< The file with the local copy of the space's stocks.
    bool try_space = true;  ///< False to take the copy at once.
    std::chrono::milliseconds patience = std::chrono::seconds(2);
};

/** Whether a stock is a bar, plate, tube or angle of metal (R-MACH-001): it has no grain, no length and no board feet. */
bool is_metal(std::string_view form);

/** What people call a form of metal, such as `Flat bar`; empty for another form. */
std::string shape_name(std::string_view form);

/** Why a stock of metal cannot have these sizes, such as a wall that fills its tube (R-MACH-001 C4); nothing when it can. */
std::optional<std::string> section_problem(std::string_view form, const Sizes &sizes);

/** Gives a round, square or tube the same thickness and width when only one of them was said. */
void even_out(std::string_view form, std::map<std::string, double, std::less<>> &actual);

/** The alloys that a metal can be chosen in (R-MACH-001 C1); empty for other stocks. */
std::vector<std::string> alloys_of(const Entry &entry);

/** The stock as a project keeps it in one alloy: called after both, with the alloy as its material. */
Entry in_alloy(const Entry &entry, const std::string &alloy);

/** The built-in stocks alone, made once. */
const Library &builtin_library();

/** The built-in stocks with those of the space, or of its local copy while it is away, and those of the member. */
Library load_library(const Reading &reading, const ReadSpace &read = &read_space);

/** The stock with an ID, or null. */
const Entry *find(const Library &library, std::string_view id);

/** Sizes of a stock to keep, or a new stock when `id` is empty. */
struct Change {
    std::string id = {};
    std::string name = {}; ///< Of a new one.
    std::string like = {}; ///< For a new one: the ID of a built-in stock, or one in the same folder, whose other fields it takes.
    std::optional<Entry> base = {}; ///< The same for one that is somewhere else.
    std::map<std::string, double, std::less<>> actual = {}; ///< In mm by `thickness`, `width`, `length` and `wall`; others stay.
    std::string unit = {}; ///< Of a new metal: `in` or `mm`, the one that it is sold by; mm when empty.
};

/** Why sizes cannot be those of a stock, naming the field (R-WOOD-001 C6); nothing when they can. */
std::optional<std::string> size_problem(const std::map<std::string, double, std::less<>> &actual);

/**
 * Writes a change as `stock/<id>.json` into a folder; the folder `stock` is made when it is not there.
 * @param id gets the ID of the stock when it is not null
 */
std::optional<core::Refusal> save(const std::string &folder, const Change &change, std::string *id = nullptr);

/** Takes what a folder says about a stock away, so that the sizes below count again. */
std::optional<core::Refusal> remove(const std::string &folder, std::string_view id);

/** Why the stocks of a space cannot be changed here: it is away, or asks for approval and this member cannot give it. */
std::optional<core::Refusal> refuse_space(const std::string &space_folder);

/** A number with up to three decimals, without zeros at the end. */
std::string decimals(double value);
/** A length as length_text() has it, without its unit. */
std::string plain_length(double length, core::Units units);
/** A length with its unit as a shop writes it: a fraction when it is one of 32nds, else up to three decimals. */
std::string length_text(double length, core::Units units);
/** A length as a member reads it: `text`, a fraction in inches, and `exact` with decimals (UXR-WOOD-001 C1; `length_texts` in the schema). */
json::Value shown_length(double length, core::Units units);

/** The sizes as cards and lists show them: `cross`, `rest`, `exact`, `thickness`, `width` and `length` (`stock_texts` in the schema). */
json::Value texts(std::string_view form, const Sizes &sizes, core::Units units);

/** Sizes as JSON. */
json::Value to_json(const Sizes &sizes);

/** Sizes from JSON, with 0 for those that are not there. */
Sizes sizes_of(const json::Value *value);

/** What a project keeps of a stock: `source` in the schema. */
json::Value source_json(const Entry &entry);

/** A stock from what a project kept of it. */
Entry entry_of(const core::Source &source);

/** As `stock_library` in the schema says. */
json::Value to_json(const Library &library);

} // namespace stock
