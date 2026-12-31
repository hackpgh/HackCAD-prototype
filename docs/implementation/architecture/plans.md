---
title: Printed plans
---

# Printed plans

How a woodworking project becomes a set of pages for the shop, as the code on `main` is built (#82). It implements R-WOOD-019, the work of A-WOOD-1 with
A-DRW-1, A-XCH-1 and A-UI-1, in the window DLG-WOOD-03. The pages use the look of the [drawing sheets](drawings.md), the lists of the
[cut list](cut-list.md), the order of the [test fit](test-fit.md) and the tiles of the [turning template](turning.md).

## What a member can do

**Plan set** in the Drawing workspace, **Print plans** in the Woodworking tools or **Print order** in Test fit opens a window with a tick for each sheet and small
pictures of all pages. **Export PDF** asks for a place and writes one file on Letter or Tabloid paper, with "Sheet n of m" on every page.

| Sheet | What is on it |
|---|---|
| Overall | Front, side and top, with the outer sizes |
| Exploded | The parts pulled apart, numbered in build order, with a list of names |
| One for each part that is cut | Three views with sizes, the stock and how many to make. Equal parts share a sheet; mirrored parts do not |
| Joinery details | One enlarged view for each kind of joint, four on a page; there only when the project has joints |
| Cut list | The rows of the cut list, over more pages when they need it |
| Sheet layout | The parts on their sheets; there only when parts are cut from sheets |
| 1:1 templates | One for each part with a curved edge, over pages that overlap, with marks for taping and a check square |

- Sizes are fractions down to 1/32 in, or millimetres in a metric project.
- A picture can be dragged to another place, or moved with Alt and an arrow key. The pages of one sheet stay together.
- When Test fit has found something, an amber line says so. **Look first** closes the window and opens Test fit. The export works all the same.
- The paper, the ticks and the order are kept with the project once the file is written, as one step of Undo. **Cancel** keeps nothing.
- [Export by process](processes.md) writes the same pages as `plans.pdf` beside the cut list.

## Which parts have a page

The rule is that of [How each body is made](processes.md): bodies that are cut. Printed and bought parts can be seen in Overall and Exploded, but have no page, no row
in the cut list and no template. Reference bodies are in nothing. A part whose step failed has no page either; the window and the printed
cut list name it, because the file alone would not tell that it is missing. The same goes for a drawn part that is not placed in Assembly while others are. How many to
make is the number of the [cut list](cut-list.md), which counts the placings.

A **curved edge** is an arc or a curve in the outline of a part, seen on its broad side, or on a narrow side when it is longer than twice the thickness. Holes,
pockets and small rounded corners do not count.

## How the parts fit together

```mermaid
flowchart TD
  model["a snapshot of the model"] --> parts["equal parts together<br/><small>plans/parts.cpp</small>"]
  parts --> pages["pages in mm on paper<br/><small>plans/views.cpp</small>"]
  choice["paper, order, ticks<br/><small>plans/choice.cpp</small>"] --> pages
  pages -->|"view plan_set"| drawn["pages that can be painted<br/><small>shell/plan_pages.cpp</small>"]
  drawn --> small["small pictures<br/><small>shell/plan_thumbnails.cpp</small>"]
  drawn --> pdf["PDF<br/><small>shell/sheet_pdf.cpp</small>"]
```

| File | What it does |
|---|---|
| `src/core/plans/plans.h`, `views.cpp` | The view `plan_set`: which sheets there are, and their pages |
| `src/core/plans/choice.h` | The command `set_plan_set`, and what it keeps |
| `src/core/plans/parts.h` | Lays each part flat, and finds equal ones |
| `src/core/plans/three_views.cpp`, `exploded.cpp`, `joinery.cpp` | The drawn sheets |
| `src/core/plans/templates.h` | Finds curved edges and tiles the templates |
| `src/shell/plan_set_dialog.h` | The window |
| `src/shell/plan_pages.h` | Paints a page, on the screen and into the PDF |

Nothing drawn is stored: the project keeps only `planSet`, and the pages are worked out from the model each time. Closing the window in the middle of
the work stops it. The pages are read and the PDF is made on other threads, and the pictures are painted one after another, so the program can be used
meanwhile.

## Tests

`tests/core/plans/` checks the sheets, their sizes and words against the coffee table and the bookshelf. `tests/shell/plan_set_test.cpp` drives the window with
the mouse and the keys, reads the PDF back and measures the outline of a template and its check square. `tests/shell/screens/dlg_plan_set.cpp`
draws the window in its states and compares it with its clauses.

## Known limits

- **Not tried in the shop:** no page was printed on paper, and nothing was built from one yet. Check the square on each template page with a ruler, and
  print with "Actual size".
- **Our own choices, without a published source:** what counts as a curved edge, four joints on a page and at most 14 sizes along each direction. Where more are
  needed, a line on the page says how many sizes have no room.
- **The number of sheets differs from the tutorial**, which was written before the program: the coffee table has eight sheets and a template.
- **Only Letter and Tabloid**, no A4 or A3.
- **The pages cannot be edited.** A drawing with sizes of your own is made as a [drawing sheet](drawings.md).

## Revision history

| Version | Date | Change |
|---|---|---|
| 1 | 2026-12-28 | The page: printed plans (#82) |
| 2 | 2026-12-30 | How many to make follows the placings in Assembly (#418) |
