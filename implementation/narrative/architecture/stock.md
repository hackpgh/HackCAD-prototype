---
title: Lumber and sheet goods
---

# Lumber and sheet goods

How boards and sheets with their true sizes are kept, chosen and used in a project, as the code on `main` is built (#73). It
implements R-WOOD-001 (the stock library) and R-WOOD-002 (the stock of a project), on the screen SCR-WOOD-01 and the rule UXR-WOOD-001.
A stock is M-STOCK-1; the library is the work of A-LIB-1, and what a project keeps that of A-DOC-1.

## What a member can do

- The shelves **Lumber** and **Sheet goods** of the Library rail hold cards with the name and the true size:
  "Plywood, 3/4 in (birch)" over "actual 0.71 in · 48 × 96". The search of the rail finds them too.
- **Use this stock**, a double-click or Enter gives the stock to the selected parts, or to the parts drawn next. In an empty project
  the board also lies at the origin, to draw on. A card can be dragged into the view for the same. The board is no part.
- **Set as project stock**: new parts start with it, and `stock.thickness` in a formula is its thickness.
- A click on a card opens the stock in the properties: what it is sold as and what it really is, the source of its sizes, what a rough
  board is **milled to** (a thickness, or a square such as `leg_sq`), and **Edit sizes**, for the board that was measured in the shop.
- The list **Stock** in the corner of the view shows what the project uses. It steps aside while a sketch is open or a tool is at
  work, so that it never lies over the drawing. "From Plywood, 3/4 in (birch)" in the
  [Parameters panel](parameters.md) opens the same panel.

## How the parts fit together

```mermaid
flowchart TD
  data["data/stock/*.json<br/><small>built into the program</small>"] --> load["stock::load_library()<br/><small>src/core/stock/library.cpp</small>"]
  space["space folder/stock/*.json<br/><small>or the local copy</small>"] --> load
  mine["member's folder/stock/*.json"] --> load
  load -->|"hc_load_stock"| shelf["StockLibrary<br/><small>read beside the window</small>"]
  shelf --> cards["cards and panel<br/><small>stock_cards, stock_panel</small>"]
  cards -->|"hc_change_stock_library"| mine
  cards -->|"use_stock, change_stock"| project["project<br/><small>a copy of every stock it uses</small>"]
  project --> names["stock.thickness, stock.width<br/><small>core/params/stock_sizes.cpp</small>"]
  project -->|"view stock"| list["the list Stock and the board at the origin<br/><small>stock_list, stock_mode</small>"]
```

| File | What it does |
|---|---|
| `data/stock/*.json` | The built-in table: softwood, hardwood, plywood, MDF and hardboard, with the source of each size |
| `src/core/stock/library.h` | Reads the three layers, keeps other sizes and new stocks, writes sizes as text |
| `src/core/stock/project.h` | The commands `use_stock` and `change_stock` and the view `stock` |
| `src/core/params/stock_sizes.h` | What a board is milled to, by a formula like any other, and the values that `stock.*` gives |
| `src/core/hc_stock.cpp` | `hc_load_stock`, `hc_stock_text`, `hc_free_stock`, `hc_change_stock_library` |
| `src/shell/stock_mode.h` | Joins the cards, the panel, the list, the view and the project |
| `src/shell/stock_library.h`, `stock_facts.h` | Read the library beside the window, and keep what the window knows of a stock |
| `src/shell/library_shelf.h` | `LibraryShelf`, which `StockLibrary` and the [bit library](tool-library.md) share: whose library, the folders, the two jobs and the signals (#405) |
| `src/shell/stock_picture.h` | The pictures of boards and sheets |

## The library

A file holds one stock, or `entries` that share what is written beside them; `library.h` lists the fields. Files are read in the order
built in, space, member. A file for a stock that is there already needs only its `id` and what is different, so what a member
corrects is one small file, and **Reset to library** deletes it. The sizes below a change stay known (`below`), which is what the panel
compares with: "edited · library says 23/32 in". A file with a fault is ignored and named with its field.

- **The space folder** may be slow or away. `StockLibrary` reads on a thread of its own, first with the local copy and then with the folder,
  for at most two seconds. When the folder is away the copy (`cache/space-stock.json`) serves. The member's own stocks are always there.
- **What is entered for the space goes in at once**, unless the space has turned approval on ([space library](space-library.md)). Then only
  somebody who may approve changes the sizes for everyone. Others are told so and can keep them in their own library: there is no waiting list for
  stock sizes, as there is for parts.

### Where the sizes come from

Checked on 2026-12-25. Every entry names its source, and says so when a size is not confirmed.

| Stock | Source | Result |
|---|---|---|
| Softwood 1×2 to 2×12 | NIST PS 20-20, Table 3, dry | Confirmed. The length of 96 in is a choice |
| Plywood 1/2 and 3/4 in | NIST PS 1-19, Table 10 | Confirmed: 15/32 and 23/32 in |
| Plywood 1/4 in | NIST PS 1-19 | **Not confirmed**: 7/32 in; the standard allows 0.219 to 0.281 in |
| Birch plywood 3/4 in | ANSI/HPVA HP-1-2024 | **Not confirmed by a maker**: 0.71 in is inside the limits (0.703 in and more) |
| MDF 1/4, 1/2 and 3/4 in | ANSI A208.2-2022 | Confirmed, ± 0.005 in. Sheets are often sold as 49 × 97 in |
| Hardboard 1/8 and 1/4 in | ANSI A135.4-2012, Table 2 | Nominal values; the standard allows 0.115 to 0.155 and 0.210 to 0.265 in |
| Rough hardwood 4/4 to 12/4 | NHLA rules, 2023 | Thickness confirmed. Boards come in random widths: 6 × 96 in is an assumption |

## In a project

A project keeps a copy of each stock it uses, so it opens without the library: `stock` is that of the project, `nextStock` the one for the parts
drawn next, `laidStock` the one at the origin, and each part has its own. `use_stock` takes the copy that the project has already, with the
sizes corrected there. A new part gets the next stock, else that of the project; choosing the project's stock clears the next one.

`change_stock` changes every copy with the same ID: the actual sizes, or what a rough board is milled to. The formula of a milled size follows a
parameter that is renamed, keeps it from being deleted, and is worked out again when the parameter changes. A value above the rough thickness is refused with "A
board can't be milled thicker than it is", also when it comes from changing the parameter. `stock.thickness` and `stock.width` are then the milled sizes, and
every step that uses them follows in the same undo step.

## Known limits

- **One milled size for each stock.** A project that needs walnut 4/4 at 3/4 and at 1/2 in needs a second entry in the library.
- **The measured rack** (R-WOOD-001 TC-M1) has not been done: nobody has compared the table with the boards of the shop yet.
- **The test of R-WOOD-002 C5** cuts its dado with a plain step whose width reads `stock.thickness`: it is older than the joints, which came with R-WOOD-005 and R-WOOD-006 ([Joinery](joinery.md)).
- **No lengths, grades or prices.** One length per board; the grade is chosen in the [lumber order](cut-list.md), for the whole project. [Metal stock](metal-stock.md) has a page of its own.
- **The board at the origin** is drawn by the shell and is not in an export or a drawing.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-26 | The page: the stock library, the stock of a project, the panel and the list (#73) |
| 2 | 2026-12-26 | Parts are cut from a stock on a [page of their own](stock-cuts.md) (#75) |
| 3 | 2026-12-27 | [Joints](joinery.md) and [cabinets](cabinets.md) exist and use the stock (#77) |
| 4 | 2026-12-27 | The shell files of the library and the pictures (audit, #371) |
| 5 | 2026-12-27 | Cut list and lumber order (#81) |
| 6 | 2026-12-28 | Metal has a [page of its own](metal-stock.md) (#84) |
