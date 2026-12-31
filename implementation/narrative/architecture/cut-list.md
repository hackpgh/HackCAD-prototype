---
title: Cut list, lumber order and sheet layout
---

# Cut list, lumber order and sheet layout

How a woodworking project says what to cut, what to buy and where to cut it, as the code on `main` is built (#81). It implements R-WOOD-016 (cut list),
R-WOOD-017 (board feet and lumber order), R-WOOD-018 (sheet layout) and the rows of R-WOOD-007 (parts that got longer), the work of A-WOOD-1, on the
screen SCR-WOOD-08. The parts come from [Cutting parts from stock](stock-cuts.md), [Joinery](joinery.md),
[Cabinets, drawers and panels from boards](cabinets.md) and [Turning](turning.md).

## What a member can do

**Cut list** in the Woodworking tools opens a panel below the view. It stays open while other tools work, and follows every change.

- **Cut list** has the parts by stock, the largest first, with what to buy in the heading. Equal parts share a row with a quantity. A part that a joint
  made longer has its full length and a note such as "+1 in tenon, 2 ends". A click on a row selects its parts in the view, and the reverse. **Rough
  sizes** adds 1/4 in of thickness and 1 in of length to parts of rough boards.
- **Lumber order** has what to buy: board feet with a share for waste, pieces, lengths or sheets.
- **Sheet layout** shows the parts on each sheet, how much of it is used and the first three cuts.
- **Save CSV** writes the cut list for a spreadsheet. **Print** prints the open tab, or makes a PDF with the print window of the system. Where the names of the tabs would lose
  their room, the buttons stand in a row of their own below them.

## Which parts are listed

The rule is that of [How each body is made](processes.md): only bodies with the process cut. Reference bodies and bought parts are in none of the three lists.

| Part | Its rows |
|---|---|
| Cut from stock, or drawn and given a stock | Its size after all steps, along its own sides |
| Panel from boards | Its boards, not the panel |
| Turned part | Its square blank |
| Copies of a pattern | Each copy counts |
| Placed in [Assembly](assembly.md) | As often as it is placed, by the [count of the parts list](bill-of-materials.md#one-count-for-every-list); once while nothing is placed |
| Drawn, but not placed while others are | No row; a line names it in all three tabs: "Not placed in Assembly, not listed: Knob" |
| No stock chosen | Below "Pick a stock"; not in the order or the layout |
| Has a stock, but is printed or made on a CNC machine, such as the insert of an inlay or a part from [metal stock](metal-stock.md) | No row; a line below the list names it |
| Has no shape because a step failed | No row; a line below the list names it |

## How the parts fit together

```mermaid
flowchart TD
  model["the model"] --> pieces["pieces to cut<br/><small>stock/cut_list.cpp</small>"]
  pieces --> list["rows and CSV<br/><small>stock/cut_list.cpp</small>"]
  pieces --> layout["parts on sheets<br/><small>stock/sheet_layout.cpp</small>"]
  pieces --> order["lumber order<br/><small>stock/lumber_order.cpp</small>"]
  layout -->|"number of sheets"| order
  list --> panel["panel below the view<br/><small>shell/cut_list_mode.cpp</small>"]
  order --> panel
  layout --> panel
  panel --> paper["print, PDF, CSV"]
```

| File | What it does |
|---|---|
| `src/core/stock/cut_list.h` | The pieces, the rows, the CSV file, and the command `set_cut_list` |
| `src/core/stock/lumber_order.h` | What to buy of each stock |
| `src/core/stock/sheet_layout.h` | Places parts on sheets |
| `src/shell/cut_list_mode.h`, `cut_list_panel.h` | The tool, and the panel with its three tabs |
| `src/shell/cut_list_page.h`, `lumber_order_page.h`, `sheet_layout_page.h` | One tab each |
| `src/shell/cut_tables.h`, `sheet_layout_drawing.h` | Draw the tables and the sheets, in the window and on paper |
| `src/shell/file_saving.h` | Asks for a file and writes it; the PDF dialogs and the plan set use it too |

Nothing of the three lists is stored. The project keeps only `cutList`, with the waste, the kerf and the grain setting, once somebody changed one of them.
The views `cut_list`, `cut_list_csv`, `lumber_order` and `sheet_layout` are read on another thread, so the window never waits for them.

## Counting board feet

One board foot is 144 cubic inches. For a rough board the thickness is the one it is sold as (4/4 is 1 in), the width that of the part, and the length that of the
part plus 1 in. A square blank is as wide as the board is thick.

- Lumber under 1 in counts as 1 in, as in rule 16 of the hardwood association's
  [measurement rules, 2023](https://www.cypressinfo.org/wp-content/uploads/2025/06/2023-rulesbook_english_web-2.pdf) (checked 2026-12-27).
- Stock under 3/4 in is bought by the piece, 1 in larger than the part on every side.
- Boards such as 2×4s are bought by the length, with the kerf between two parts. Softwood is counted by its nominal size
  ([PS 20-20](https://www.alsc.org/greenbook%20collection/ps20.pdf), 2.2; checked 2026-12-27).
- Waste is 20 % for the grade FAS, 30 % for #1 common, or a typed number. It is one number for all rough lumber of the project.

## Laying out sheets

Every cut goes from one side of the remaining piece to the other, as a table saw needs it. The program places the parts in many orders and keeps the layout with the
fewest sheets. The amount of work is fixed, not the time, so every computer finds the same layout. Optimise becomes Cancel while it works.

The kerf is the widest of the saws the parts were cut with, or 1/8 in. When a part, its name, how often it is placed, the kerf or the grain setting changes, the old layout is drawn paler
and marked "Out of date" until Optimise is clicked or the tab is opened again.

## The CSV file

UTF-8, one header row, one row for each row of the list. A project in inches has every size twice, as a fraction and as a decimal; one in millimetres has decimals only.
A text that starts with `=`, `+`, `-` or `@` gets an apostrophe in front, because a spreadsheet would run it as a formula. This also applies to
notes such as `+1 in tenon`. [Export by process](processes.md) puts the same file, `cut-list.csv`, into the folder of the cut parts.

## Tests

`tests/core/cut_list/` checks the rows, the order and the layouts against the tables of the tutorials, and reads the CSV back.
`tests/shell/viewport_cut_list_test.cpp` drives the panel with the mouse, saves and prints, at 100 % and at 200 %. `tests/shell/screens/wood_cut_list.cpp`
draws the screen in its states and compares it with its clauses.

## Known limits

- **Not tried in the shop:** nobody has bought lumber or cut a sheet from these lists yet.
- **Numbers without a published source:** the waste of 20 % and 30 %, the limit of 3/4 in for buying by the piece, 1/4 in and 1 in for rough sizes, and rounding to
  whole board feet. The grade rules say how much of a board is clear, not how much a project wastes.
- **A row has the name of its first part.** A top, a bottom and shelves of the same size are one row called Top.
- **Ready boards are not split along their length:** each part takes the full width of a board, and no waste is added.
- **The layout is good, not proven to be the best.** Parts that are not rectangles take the rectangle around them.
- **A drawn part that is thicker than its stock** is not pointed out.
- **A spreadsheet can take 3/4 for a date.** Use the columns with decimals.
- **The printed sheet layout** and the CSV file do not name the parts that are not placed; the panel does.
- **No prices**, no list of offcuts, and no cut list on a [drawing sheet](drawings.md). The [plan set](plans.md) has the cut list and the layout beside the drawings.
- **At 200 % in a small window** (1280 × 800) the panel covers the lower edge of the view, and the sheet layout has to be scrolled.
- **Reasons stay in English**, as with [Joinery](joinery.md#known-limits).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-27 | The page: cut list, lumber order and sheet layout (#81) |
| 2 | 2026-12-28 | The cut list and the sheet layout are in the [plan set](plans.md) too (#82) |
| 3 | 2026-12-30 | Parts count as often as they are placed (#418) |
