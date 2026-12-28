---
title: Cutting parts from stock
---

# Cutting parts from stock

How a part is cut from a board or a sheet and keeps its stock, its grain and its finished size, as the code on `main` is built (#75). It
implements R-WOOD-003 (cut a part from stock) and R-WOOD-004 (grain direction and the space's saw), on the screen SCR-WOOD-02 with the rule
UXR-WOOD-001. The step is one of the features of M-FEAT-1 that A-EVAL-1 works out; the saw is a profile of A-PROF-1. The boards and sheets
themselves are on the page [Lumber and sheet goods](stock.md).

## What a member can do

1. **Cut from stock** in the toolbar, or in the search. Without a stock the tool says "Pick a stock first" and opens the shelf; a
   double-click on a card is enough. The sheet or board then lies at the origin.
2. **Drag a rectangle on the sheet**, along the board for a board, or only type: 20, Tab, 14. A board needs a length only. Sizes can be formulas.
   The orange dashed lines beside the rectangle are what the saw takes away.
3. **See the grain.** Lines and an arrow with the word "grain" lie on the rectangle, and the panel asks "along the 20 in side" or "along the
   14 in side"; for a square "along the length" and "along the width". The grain of a sheet runs along the sheet, so the other choice turns
   the rectangle on it. MDF says "MDF has no grain", and a direction can be picked all the same.
4. **Name it and press Enter or OK.** The part is as thick as the stock really is, has the process `cut`, and one Undo removes it.

A part that the stock cannot give turns red, with the reason: "Longer than the sheet (96 in)". A cut that is opened again in the history shows the same
panel; its sizes and its grain can be changed, and the part keeps the saw it was cut with. A selected part shows its arrow in the view
and, under its process in the properties, its stock, its finished size and its grain.

## How the parts fit together

```mermaid
flowchart TD
  drag["drag, typed sizes, grain, name<br/><small>stock_cut_mode, stock_cut_panel</small>"] -->|"add_stock_cut, edit_stock_cut"| step["step stock_cut<br/><small>first step of a new part</small>"]
  stock["the project's copy of the stock<br/><small>M-STOCK-1</small>"] --> plan["thickness, width of a board, largest piece<br/><small>core/eval/model_stock.cpp</small>"]
  step --> plan
  plan --> body["body"]
  body --> later["pockets, slots, tenons"]
  later --> view["view stock_cuts<br/><small>finished size, grain, saw</small>"]
  view --> arrow["arrow and line in the properties<br/><small>stock_cuts</small>"]
  saws["data/saws, space folder/saws"] -->|"hc_load_saw_profiles"| library["SawLibrary<br/><small>read beside the window</small>"]
  library --> drag
```

| File | What it does |
|---|---|
| `src/core/eval/model_stock.h` | The step `stock_cut`: the sizes of the body, and what the stock cannot give |
| `src/core/stock/cut.h` | The commands `add_stock_cut` and `edit_stock_cut` and the view `stock_cuts` |
| `src/core/saws/profile.h` | Saw profiles: the built-in one and those of a space |
| `src/core/profile_layers.h` | How the files of a layer go into the list, shared with [cutting profiles](cutting.md) and [printers](printers.md) |
| `data/saws/table-saw.json` | The shipped "Table saw": 1/8 in, grain kept |
| `src/core/hc_saws.cpp` | `hc_load_saw_profiles`, `hc_saw_profiles_text`, `hc_free_saw_profiles` |
| `src/shell/stock_cut_mode.h` | The tool: the drag, the typed sizes, the rectangle with its grain and its saw cuts |
| `src/shell/stock_cut_panel.h` | The panel: steps, stock, grain, name, saw cut, reason |
| `src/shell/stock_cuts.h` | Reads `stock_cuts`; `StockCutFacts` shows the arrow and the line of a selected part |
| `src/shell/saw_library.h` | The saw of the space, read on a thread of its own |

## What is kept, and where

- **On the part:** its stock, as for every part ([Lumber and sheet goods](stock.md#in-a-project)). `add_stock_cut` makes the part and its step
  in one, so there is one undo step.
- **On the step:** `length`, `width`, the corner `at`, the `angle` about it, the `grain` and a copy of the `saw`. The
  thickness is not kept: it is that of the stock, so a stock that is measured again changes the part.
- **Nowhere: the finished size.** The view `stock_cuts` works it out from the body as it is after all its steps, along the part's own directions. A
  tenon makes the part longer, a pocket changes nothing; a part that a [joint](joinery.md) made longer has a note that says so. The [cut list and the sheet layout](cut-list.md) measure parts the same way.

The grain is `length` or `width`, one of the part's own directions, so it turns with the part. When nobody picked one, the step is made with that of the
stock; a material without grain gets none.

## How large a part may be

The length and the width are measured against the largest piece of the stock in the way the grain runs: a part of 50 × 60 with its grain along the 60 is
refused on a sheet of 48 × 96, with "Wider than the sheet (48 in)". The tool does not turn such a part by itself, as its grain would then run the
other way. A part of a material without grain may lie either way, until somebody picks a direction. A step that is there already and no longer
fits, for example after the stock was changed, says the same in the history.

## The saw

A space sets its saw with a file in the folder `saws` of its shared folder. It takes the place of the shipped one by having the same `id`:

```json
{ "id": "table-saw", "name": "Table saw", "kerf": 2.4, "keepGrain": true }
```

`kerf` is in mm. The space folder may be slow or away: `SawLibrary` reads beside the window for at most two seconds, and until then, and without the
folder, the shipped saw counts. A file with a fault is left out. A part keeps a copy of the saw it was cut with, so a project opens without the profile.

| Value | Source, checked on 2026-12-26 | Result |
|---|---|---|
| Kerf 1/8 in (3.175 mm) | Freud, blade P410, a general-purpose blade for table saws | Confirmed: 0.126 in |
| Thin-kerf blades, for the example above | Freud, blade LU83R010 and its other sizes | 0.083 to 0.106 in, so a space with such a blade should set its own value |

The cut that a saw really makes depends on the blade and on how true it runs; measure a test cut.

## Tests

`tests/core/stock_cut_test.cpp` has the sizes, the refusals, the later steps, the turned part and the saw profiles;
`tests/shell/viewport_stock_cut_test.cpp` drives the tool with the mouse and with the keys alone, at 100 % and at 200 %. The screen is
compared with its clauses and drawn in five states by `tests/shell/screens/wood_cut.cpp`.

## Known limits

- **Parts are not laid out side by side.** Without a drag the rectangle starts at the corner of the sheet, so a second part that is only typed
  lies where the first one does.
- **One saw.** Only the profile with the ID `table-saw` is used; others in the folder are read but cannot be chosen.
- **Wider than the stock** a part cannot be here; [Panel from boards](cabinets.md) makes a wide panel.
- **Copies** made by a mirror or a pattern, and the halves of a split, are not in `stock_cuts`: it has the parts that start with a cut.
- **At 200 % in a small window** (1280 × 800) the open panel covers the end of the hint row, as with every tool, and the grain choice has to be
  scrolled to. The sizes card keeps off the panel. The covered hint row is queued as #377.
- **Not tried in the shop:** nobody has cut a part from these sizes yet.
- **The word "grain"** can stand in the corner of the view, away from its arrow (queued, #376).
- **Clauses without an automated test** are queued as #375.

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-26 | The page: Cut from stock, the grain and the saw (#75) |
| 2 | 2026-12-26 | The note of a part that a joint made longer (#76) |
| 3 | 2026-12-27 | Panels from boards exist (#77) |
| 4 | 2026-12-27 | The saw files are loaded by the loader that all profile files with an ID share (#373) |
| 4 | 2026-12-27 | Queued fixes and tests named (audit, #371) |
| 5 | 2026-12-27 | The [cut list and the sheet layout](cut-list.md) use the size, the grain and the kerf (#81) |
| 6 | 2026-12-28 | [Printed plans](plans.md) exist (#82) |
