---
title: Drawing sheets
---

# Drawing sheets

How a part becomes a sheet of paper with projected views and a title block, as the code on `main` is built (#67). It implements
R-DRW-001 (a new sheet with standard views), R-DRW-002 (hidden-line views) and R-DRW-003 (the title block and a sheet that follows the
model) for A-DRW-1 and M-DRW-1, on DLG-DRAW-01 (New sheet) and SCR-DRAW-01 (the Drawing workspace).

## What the document keeps

A sheet in the document (`sheet` in the schema) keeps its paper, its views (kind, part, scale, middle on paper, hidden lines, tangent
edges, reference bodies, whether it is freed from its parent) and the title-block cells the member typed. It never keeps lines: those
are computed from the bodies each time the sheet is read, so a sheet follows every change of its part (R-DRW-003 C4).

```mermaid
flowchart LR
  cmd["add_sheet, move_view, set_view,<br/>set_title_cell, delete_sheet"] --> doc["Document: sheets"]
  doc --> read["view sheet"]
  bodies["Bodies of the part"] --> hlr["kernel::hidden_lines<br/><small>Open CASCADE HLR</small>"]
  hlr --> tidy["drawing::tidied<br/><small>one line per edge</small>"]
  tidy --> kept["Kept by body keys<br/><small>512 views</small>"]
  kept --> read
  read --> page["DrawingPage, SheetPaper"]
```

## The core

| File | What it does |
|---|---|
| `src/core/kernel/hidden_lines.cpp` | `hidden_lines()`: visible and hidden edges of shapes seen along a direction, circles as circles, outlines of round faces, smooth edges only when asked; Open CASCADE's `HLRBRep_Algo` (`TKHLR`) |
| `src/core/drawing/lines.cpp` | The look of each standard view (front, top, right, bottom, isometric), the axes of round faces, `tidied()` (pieces merged, hidden lines under visible ones left out), and the kept lines by the keys of the bodies and the view's settings (C7) |
| `src/core/drawing/layout.cpp` | Paper sizes (Letter, Tabloid, A4, A3, landscape or portrait), the frame and title block, the scales of each kind of units, first or third angle, the flat-part arrangement (top, bottom, isometric), and the largest scale at which the views fit; the next larger sheet when none does |
| `src/core/drawing/title_block.cpp` | The cells: part, material, scale, sheet size, date, units, projection; filled from the model unless typed |
| `src/core/drawing/sheet.cpp` | The sheet as the document writes it; the parent a projected view stays in line with (R-DRW-002 C6) |
| `src/core/drawing/commands.cpp` | The commands; moving a parent moves the views in line with it |
| `src/core/drawing/views.cpp` | The views `sheet_plan` (what New sheet would make, with the scales to choose from and the reason when nothing fits), `sheet` (the lines of every view on paper) and `sheets` |

`sheet_plan` and `sheet` are read apart from the model (`apart_views`), so that a window reads them on a thread of its own and a newer
question cancels an older one. A view of a part that fails or was deleted keeps its place, gets no new lines and says why (C6).

## The window

- **Drawing workspace (SCR-DRAW-01).** `DrawingMode` puts `DrawingPage` over the 3D view while Drawing is shown. On its left the sheet
  list (E2) with New sheet at its end (with no sheet, "No drawings yet · Click New sheet to draw a part" above it) and Delete sheet in a sheet's menu; the rest is `SheetPaper` (E1), which draws the paper, the
  frame, the views with their hidden lines dashed and axes dash-dotted, and the title block. A click chooses a view, a drag moves it
  and the views in line with it; Alt (Option on a Mac) moves a projected view out of line, which frees it. None of the drawing tools of E4 is built, so the context toolbar
  says "Drawing · no tools here yet", as other workspaces without tools do. The properties (E7) show the chosen view: scale from the scales of the document's units, hidden
  lines, tangent edges and reference bodies; a change is one undo step.
- **New sheet (DLG-DRAW-01).** `NewSheetDialog` lists the parts with solid bodies, the sheet sizes and the orientation, chosen from the
  project type (Letter and third angle in inches, A4 and first angle in mm, the flat-part views for woodworking), and a preview from
  `sheet_plan` that is read again on each change. Nothing to draw and a part too big for the sheet are its two other states; Use
  Tabloid (or A3) chooses the larger sheet.
  The template (E4) is one of Plain, Shop drawing, Woodworking plan and Casting, in a grid of two by two; the choice is kept with the sheet, and
  the scale the preview picked is shown above it (R-DRW-001 C9).
- **Responsiveness.** Both the page and the dialog read on a background job (`Job`, as the viewport's rebuild does); the window keeps
  answering while a large part is projected, and a newer change cancels the older reading.

Not built yet: the drawing tools of E4 (dimensions, notes, section and detail views), E5, E6 and E8 of SCR-DRAW-01, the label and
tolerance of a view, its states S3, S5 and S6, the interactions I2 and I4 to I8, the announcement A1, thumbnails in the sheet list and
in New sheet, casting views (they are drawn as plain parts), and filling "drawn by" from the member (R-DRW-003 C1).

| Test | What it checks |
|---|---|
| `drawing.*` in `tests/core/drawing_test.cpp` | R-DRW-001 TC-1 to TC-3, C1, C4, C7, C8; R-DRW-002 TC-1 to TC-3, C6; R-DRW-003 TC-1, TC-2 (a sheet of a part with 50 features follows a change within 1 s), C6 |
| `title_block.*` in `tests/core/title_block_test.cpp` | R-DRW-003 TC-1 on `title_block.cpp` alone: each cell from the model, a typed cell kept until cleared, an empty material cell, units and tolerance, the sheet number |
| `hidden_lines.*` in `tests/core/hidden_lines_test.cpp` | The adapter: a block with a blind hole seen from above and the front |
| `drawing_sheets_test` | R-DRW-001 TC-4 (the type chooses the sheet), TC-5 (the four templates in New sheet, the sheet keeps the one chosen), R-DRW-002 TC-4 (a dragged view stays in line), R-DRW-003 TC-3 (a sheet keeps its lines when reopened) |
| `screens_test`, `appearance_test`, `idle_test` | SCR-DRAW-01 (with sheets, none, a deleted part) and DLG-DRAW-01 (a part, nothing to draw, too large) |
