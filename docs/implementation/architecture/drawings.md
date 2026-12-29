---
title: Drawing sheets
---

# Drawing sheets

How a part becomes a sheet of paper with projected views, dimensions and a title block, as the code on `main` is built (#67, #68, #69, #70, #72). It
implements R-DRW-001 (a new sheet with standard views), R-DRW-002 (hidden-line views), R-DRW-003 (the title block and a sheet that
follows the model), R-DRW-004 (dimensions), most of R-DRW-005 (Import model dims), R-DRW-006 (sections and details), R-DRW-007 (hidden depths), R-DRW-008 (hole tables),
R-DRW-009 (callouts of holes and threads) and R-XCH-009 (PDF) for A-DRW-1, A-XCH-1 and M-DRW-1, on DLG-DRAW-01 (New
sheet), SCR-DRAW-01 (the Drawing workspace) and DLG-EXPORT-03 (PDF options).

## What the document keeps

A sheet in the document (`sheet` in the schema) keeps its paper, its views (kind, part, scale, middle on paper, hidden lines, tangent
edges, reference bodies, whether it is freed from its parent), its dimensions and the title-block cells the member typed. It never keeps
lines: those are computed from the bodies each time the sheet is read, so a sheet follows every change of its part (R-DRW-003 C4).

A dimension keeps its view, the edges or corners it measures by their [names](naming.md), or the sizes of the model it shows, where its
label is relative to what is measured, and what it measured when that was found last. The value is never stored as something to type
over: it is measured in the model each time (M-DRW-1 I1).

A section or a detail is a view that also keeps where it was taken: the view, its line or circle in mm of the model, the corner or round
edge that an end is on, and which way it looks. Its name holds its letter, `section-A` or `detail-B`. A sheet also keeps that
the hint about hidden depths was dismissed.

A hole table keeps its view, its place, the point it is measured from when one was picked, and which hole has which tag, also the tags of
holes that are gone. Its rows are never kept: they are read off the bodies.

```mermaid
flowchart LR
  cmd["add_sheet, move_view, set_view,<br/>remove_view, set_title_cell, delete_sheet,<br/>add_dimension(s), move_, repair_,<br/>remove_dimension,<br/>add_section, add_detail,<br/>hide_depth_hint,<br/>add_, move_, remove_hole_table,<br/>set_hole_origin"] --> doc["Document: sheets"]
  doc --> read["view sheet"]
  bodies["Bodies of the part"] --> cut["kernel::behind<br/><small>only for a section</small>"]
  cut --> hlr["kernel::hidden_lines<br/><small>Open CASCADE HLR</small>"]
  hlr --> tidy["drawing::tidied<br/><small>one line per edge</small>"]
  tidy --> kept["Kept by body keys<br/><small>512 views</small>"]
  kept --> read
  bodies --> found["drawing::find<br/><small>edges by name</small>"]
  found --> read
  bodies --> plan["import_plan<br/><small>sizes, views, room</small>"]
  plan --> cmd
  bodies --> bores["kernel::bores<br/><small>round walls</small>"]
  bores --> holes["drawing::holes_of<br/><small>tables, threads</small>"]
  holes --> read
  read --> page["DrawingPage, SheetPaper"]
  read -->|"exported"| pdf["PdfDialog, sheetsToPdf()"]
```

## The core

| File | What it does |
|---|---|
| `src/core/kernel/hidden_lines.cpp` | `hidden_lines()`: visible and hidden edges of shapes seen along a direction, circles as circles, outlines of round faces, smooth edges only when asked, for which a copy of each shape gets its smooth edges marked first, since a joined cone or turned face comes without the mark on its seam and showed a line there (#339); Open CASCADE's `HLRBRep_Algo` (`TKHLR`) |
| `src/core/drawing/lines.cpp` | The look of each standard view (front, top, right, bottom, isometric), the axes of round faces, `tidied()` (pieces merged, hidden lines under visible ones left out), and the kept lines by the keys of the bodies and the view's settings (C7) |
| `src/core/drawing/layout.cpp` | Paper sizes (Letter, Tabloid, A4, A3, landscape or portrait), the frame and title block, the scales of each kind of units, first or third angle, the flat-part arrangement (top, bottom, isometric), and the largest scale at which the views fit; the next larger sheet when none does |
| `src/core/drawing/title_block.cpp` | The cells: part, material, scale, sheet size, date, units, projection; filled from the model unless typed |
| `src/core/drawing/sheet.cpp` | The sheet as the document writes it; the parent a projected view stays in line with (R-DRW-002 C6) |
| `src/core/drawing/commands.cpp` | The commands; moving a parent moves the views in line with it |
| `src/core/drawing/views.cpp` | The views `sheet_plan` (what New sheet would make, with the scales to choose from and the reason when nothing fits), `sheet` (the lines of every view on paper) and `sheets` |
| `src/core/drawing/sections.cpp` | How each view looks at the bodies, also a section and a detail: the plane of the cut, the circle, the ends found again on their geometry, and what stays uncut |
| `src/core/drawing/section_commands.cpp` | `add_section`, `add_detail` and `hide_depth_hint` |
| `src/core/drawing/section_views.cpp` | What `sheet` says besides the lines: titles, hatching, and the cutting lines and circles with their letters |
| `src/core/drawing/hatching.cpp`, `ring.cpp` | The hatching of the cut faces, and the lines of a view cut off at the circle of a detail |
| `src/core/drawing/hidden_depth.cpp` | The largest depth that no view shows, with the line of a section through it |
| `src/core/kernel/split.cpp` | `behind()`: what a plane leaves of a shape on one side |
| `src/core/attach/corner.cpp` | A corner of a body found again, as the end that two named edges share |
| `src/core/drawing/dimensions.cpp` | What can be picked in a view, what a pick measures, and what the dimensions measure now: ok, likely or lost |
| `src/core/drawing/dimension.cpp`, `dimension_layout.cpp` | The dimension as the document writes it, its label in the units of the document, and its strokes on paper in the Standard style |
| `src/core/drawing/sizes.cpp` | The sizes that drive a part, from the rules of its sketches and the settings of its steps, with the places in space they measure |
| `src/core/drawing/import.cpp`, `dimension_room.cpp` | Import model dims: the view for each size, and room for its label |
| `src/core/drawing/page.cpp` | What takes room on a sheet so far, which an import and the tags of a hole table look at |
| `src/core/kernel/bores.cpp` | `bores()`: the hollow round walls of a body, cylinders and cones, with their axes and ends |
| `src/core/drawing/holes.cpp` | The holes of a view, read off those walls and the hole steps; which of them face the viewer; the callout of a hole step |
| `src/core/drawing/hole_table.cpp`, `hole_tables.cpp` | The table as the document writes it with its tags, and its rows, its place and the places of its tags on paper |
| `src/core/drawing/hole_table_commands.cpp` | `add_hole_table`, `move_hole_table`, `set_hole_origin` and `remove_hole_table` |
| `src/core/drawing/threads.cpp` | The simplified lines of threads |
| `src/core/drawing/dimension_commands.cpp` | `add_dimension`, `add_dimensions` (an import, one step of undo), `move_dimension`, `repair_dimension`, `remove_dimension` and `remove_view`, which takes the dimensions of the view with it; the last view of a sheet stays |
| `src/core/drawing/dimension_views.cpp` | The dimensions in `sheet`, and the views `sheet_edges` (what can be picked), `dimension_of` (what a pick would measure), `dimension_at` (where its label would go) and `import_plan` |

`sheet_plan`, `sheet`, `sheet_edges`, `dimension_of` and `import_plan` are read apart from the model (`apart_views`), so that a window reads them on a thread of its own and a newer
question cancels an older one. A view of a part that fails or was deleted keeps its place, gets no new lines and says why (C6).

### Dimensions

A straight edge gives its length, a circle its diameter, an arc its radius, two parallel edges or two corners a distance, and two other
edges an angle. The value is that of the model at any scale of the view. An edge that is not seen at its true length is refused with
that reason, and an isometric view with "Dimension a flat view instead". Labels are fractions to 1/32 in for woodworking, have three
decimals for machining, and up to two decimals in mm otherwise.

What a dimension measures is looked for by name each time the sheet is read:

| State | On the sheet | In the view `sheet` with `exported` |
|---|---|---|
| `ok` | The value measured now | Included |
| `likely`: only an edge like the one it measured was found | The last value, amber, marked; the member can keep it, pick another edge or remove it | Left out |
| `lost` | The last value, amber, marked; the member can pick another edge or remove it | Left out |

`repair_dimension` with edges measures those instead; without them it accepts the guess. A step that is suppressed and brought back
brings its dimensions back too.

### Sections and details

`add_section` takes two points of a line on a view and the place of the section. The bodies are cut by the plane through the line,
square to the view, and what is left is drawn like any other view, without hidden lines at first.

- **Which way it looks** follows from the side on which it is placed: in third angle it stands on the side it is seen from, in first angle
  beyond the part. The arrows on the cutting line show it. A line gives the same section from either end.
- **Its place.** A section whose way to the right or up is that of its view stays in line with it; one that runs aslant stands alone.
- **Letters** A, B, C and so on without I, O and Q, one series for sections and details; the next one is the first that is free.
- **Hatching** is 3 mm apart on paper at every scale: at 45°, at 135° for a body that touches one at 45° (within 0.05 mm), and
  shifted by half the pitch for a third that touches both.
- **Uncut along their axis** stay the screws, bolts, nuts, washers, inserts, standoffs, shafts and lead screws of the parts library.
- **The cut follows the part.** An end on a corner, or on the centre of a round edge, goes where that goes. When it is gone, the cut stays
  where it was last.
- **`add_detail`** shows what is inside a circle at twice the scale of its view, or at `scale`.
- **Refused** are a line that does not cross the part, a circle with nothing in it, and an isometric view or a detail to take one from.
- **Removing a view** removes the sections and details taken from it, with their dimensions, in one step of undo.

Sections and details take dimensions like other flat views.

### Hidden depths

`hidden_depth()` looks for the floors of pockets and blind holes: flat faces with walls round at least half of them, and the tips of drilled holes. One is
hidden when no view shows it as a solid edge from the side and no section goes through it. A detail does not count as a view, and parts from the library
are left out. `sheet` gives the largest as `hiddenDepth`, with a line that `add_section` takes, unless the hint was dismissed.

### Hole tables

`add_hole_table` lists the holes that open towards who looks at a flat view, square to it. `holes_of()` finds them on the bodies, not in the
steps: so every copy of a pattern counts, and a circle that was cut out is a hole as well. What the size is called, such as "M5×0.8" or
"1/4-20 UNC", comes from the hole step when there is one, and so does the depth of a blind thread; the drill below it goes deeper.

- **Tags.** A letter for each size and type, from small to large, and a number, from left to right and from bottom to top. The table remembers
  which hole has which tag. A hole that moves keeps its tag; one that gets another size gets a new letter; the tag of a hole that is gone is not
  given again. So a note made in the shop stays true.
- **0,0** is the lower left corner of the view's outline, or a corner or the middle of a round edge that was picked. When that is gone, the table is
  measured from where it was last and says so (`originGone`).
- **Room.** The table goes where the sheet has room, on the right and high up if it can. A table that is higher than the frame goes on beside itself.
  A tag stands near its hole, covers no other text and no visible edge, and gets a line to its hole when it stands farther off. On a very full
  sheet it may cover an edge.
- **Refused** are a view that no hole faces, a second table for a view, and a section, a detail or an isometric view.
- A slotted hole is listed as "5.5 × 20 SLOT".

### Callouts and threads

The callout of a hole is written from its hole step (`callout_of()`), and equal holes share one with a count: "4X M5×0.8 ↧10", or "⌀6.6 THRU"
with "⌴⌀11 ↧6" below. Import model dims places them, and a click on a hole measures its diameter as before.

A thread that is not modelled is drawn in the simplified way: three quarters of a thin circle at its major diameter from above, two thin lines from
the side, dashed where the thread is hidden (`threads` of a view in `sheet`).

### Import model dims

`import_plan` collects the sizes that drive the part, leaves out reference dimensions and those already on the sheet, and joins equal
holes and radii into one with a count, such as "4X Ø6". Each size goes to a view that shows it at its true length: first one where it is
visible, then the one with the fewest dimensions. A section or a detail takes only what the other views do not show as well. Lengths stack outside the outline, 10 mm from it and 8 mm apart on paper; labels
neither overlap nor cover a visible edge. Sizes measured to a face that is [marked as machined](machined-faces.md) go first.

What finds no place is listed with the reason. Always listed are where holes stand, which the hole table says, and for now the
callouts of slotted holes (queued, #344). A depth that none of the views shows is listed too; with a section through it, the next import places it
there.

## The window

- **Drawing workspace (SCR-DRAW-01).** `DrawingMode` puts `DrawingPage` over the 3D view while Drawing is shown. On its left the sheet
  list (E2) with New sheet at its end (with no sheet, "No drawings yet · Click New sheet to draw a part" above it) and Delete sheet in a sheet's menu; the rest is `SheetPaper` (E1), which draws the paper, the
  frame, the views with their hidden lines dashed and axes dash-dotted, and the title block. A click chooses a view, a drag moves it
  and the views in line with it; Alt (Option on a Mac) moves a projected view out of line, which frees it. The properties (E7) show the chosen view: scale from the scales of the document's units, hidden
  lines, tangent edges and reference bodies; a change is one undo step. For a chosen dimension they say what it measures.
- **The toolbar (E4).** `DrawingBar` takes the place of the toolbar, always as high as the hidden toolbar would be (with pictures, or names only in a low
  window: `WorkspaceFrame::giveToolbarPlace()`), and has the tools that are built: Section, Detail, Dimension (D), Import model
  dims, Hole table, Finish symbol, Tolerance (both on the page [Machined faces and geometric tolerances](machined-faces.md)) and Export PDF. All are in the command search as well.
- **Dimension (I2, S3, S7).** `DimensionTool` lights up the edge or corner under the pointer, asks the core what the picks measure, and
  shows the dimension at the pointer until a click places it. Esc takes back the last pick, then ends the tool. A dimension can be
  dragged, and removed with Delete. One that lost its edge offers Pick another edge and Remove beside the hint bar, a likely one also
  Keep it.
- **Section and Detail (I5, I8, I9, S5).** `SectionTool` takes three clicks: two points of the line, or the middle of the circle and a point on it, and
  then the place of the new view, which is chosen afterwards. The line follows the pointer with its letter and arrows. A point near a corner or the middle of a round edge is put
  on it; a line within 2° of level or upright becomes so; a click may lie up to 12 mm beside the view. Esc takes back the last point, then
  ends the tool. `SheetEdges` reads what can be picked for this tool and for Dimension; `sheet_cuts.cpp` draws the hatching and the cutting lines.
- **The hint (E5).** "This part has hidden depths" has two buttons: Add a section starts the tool with the line drawn, so that one click places the
  section; Not on this sheet dismisses it for good.
- **Hole table (E6, I7, I10, I11).** With a view chosen, `HoleTool` gives it its table at once; otherwise a click on a view does. A table can be dragged,
  and removed with Delete. The row under the pointer and its hole light up together. Measure from another point takes a corner or a round edge,
  and Measure from the lower left corner goes back. `sheet_holes.cpp` draws the tables, tags, 0,0 and the threads.
- **Import (I4, I6).** `SheetImport` reads the plan beside the window and gives it to the core as one command. The hint bar says how many
  were placed; the properties list the others with the reason. A double click on an imported dimension opens its sketch or step in Model.
- **Keyboard and screen readers (A1).** Tab goes through the views, the dimensions, the hole tables and their rows, which are announced, for example
  "Dimension, 60 millimetres, width, front view" or "Hole A1, x 10, y 10, M5×0.8, through".
- **New sheet (DLG-DRAW-01).** `NewSheetDialog` lists the parts with solid bodies, the sheet sizes and the orientation, chosen from the
  project type (Letter and third angle in inches, A4 and first angle in mm, the flat-part views for woodworking), and a preview from
  `sheet_plan` that is read again on each change. Nothing to draw and a part too big for the sheet are its two other states; Use
  Tabloid (or A3) chooses the larger sheet.
  The template (E4) is one of Plain, Shop drawing, Woodworking plan and Casting, in a grid of two by two; the choice is kept with the sheet, and
  the scale the preview picked is shown above it (R-DRW-001 C9).
- **Responsiveness.** Both the page and the dialog read on a background job (`Job`, as the viewport's rebuild does); the window keeps
  answering while a large part is projected, and a newer change cancels the older reading.

## The PDF

One function draws a sheet, `drawSheet()` in `src/shell/sheet_drawing.cpp`: on the paper of the window, in the preview and in the file.
So what is seen is what is printed. All widths, dashes and heights of words are in mm of paper and do not depend on the scale.

| File in `src/shell` | What it does |
|---|---|
| `sheet_drawing.h`, `.cpp` | The frame, the title block, the views, the dimensions and the hole tables of a sheet, on any painter |
| `sheet_pdf.h`, `.cpp` | `sheetsToPdf()`: sheets to the bytes of a file, one page each, as large as the paper |
| `pdf_dialog.h`, `.cpp` | `PdfDialog`, DLG-EXPORT-03: which sheets, the pages, the notes, writing the file |
| `page_preview.h`, `file_saving.h` | The preview of pages, and asking for a file and writing it; the [turning template](turning.md) uses them too |
| `export_mode.cpp` | The ways in: Export PDF on the toolbar and in the command search, PDF in the Export dialog, and Ctrl/Cmd+E while Drawing is open |

The file comes from Qt's PDF writer, which embeds the part of each font that is used and writes lines as lines. Four things are done
around it:

- **Actual size (C6).** Qt cannot ask a print dialog not to fit the page. The wish `/PrintScaling /None` is put into the catalogue of the
  finished file, and the table of places at its end is corrected. A viewer may ignore the wish, so the dialog says it too.
- **The same bytes (A-XCH-1 K2).** The time of writing is taken out, the ID of the file is made from its contents, and Qt's hashes get a
  fixed order while the file is drawn: otherwise several fonts would come in another order in each run of the app. Another computer
  may have other fonts, and then another file.
- **Words that can be found (C4).** The variants of letters that a font puts in by itself (a raised colon between digits, joined letters)
  are off on sheets, as they have no text in the PDF: "1:2" could not be searched. Spaces are named as spaces.
- **Dimensions and geometric tolerances that need a look (R-DRW-004 C4, C8, R-DRW-011 C6).** The view `sheet` with `exported` leaves them out and lists them as `leftOut`. The
  dialog counts them, and Show me selects the first one on its sheet.

The sheets are read one after the other beside the window, and Export PDF waits for all of them. The file is written whole or not at
all. The folder is the one of the last export of the project. A view whose part fails or was deleted shows its message in the PDF.

The symbols ⌀ ↧ ⌴ ⌵ are not in every font. Qt takes them from another font of the computer, and the file embeds that one too, so they print anywhere.

Known limits: there are no notes on a sheet yet, so TC-2 types "Ø22 H7" into the title block and looks for it there; a dimension with a [fit](tolerances.md) says it itself. A symbol from a colour font, such as a
snowman, is drawn but cannot be searched. A printed page has not been measured with a ruler yet (R-XCH-009 TC-M1, by hand).

## Not built yet

One built clause has no test yet: the refusal of a hole table on a section, a detail or an isometric view (R-DRW-008 C8, #360).

The other tools of E4 (Add view, queued as #342, and Note, #343;
and Cut list on a sheet; the [cut list](cut-list.md) itself is a tool of the Model workspace), the label of a view, the callout of a slotted hole (R-DRW-009 C6, #344), pictures of the sheets in the sheet list and in New sheet (#345), casting views (they are
drawn as plain parts), and filling "drawn by" from the member (R-DRW-003 C1).

## Tests

| Test | What it checks |
|---|---|
| `drawing.*` in `tests/core/drawing_test.cpp` | R-DRW-001 TC-1 to TC-3, C1, C4, C7, C8; R-DRW-002 TC-1 to TC-3, C6; R-DRW-003 TC-1, TC-2 (a sheet of a part with 50 features follows a change within 1 s), C6 |
| `sheet_dimension.*` in `tests/core/dimension_test.cpp` | R-DRW-004 C1 to C8, TC-2, TC-3 and TC-5: each kind of pick at 1:2, following the model, lost, repaired, accepted and removed, units |
| `dimension_import.*` in `tests/core/dimension_import_test.cpp` | R-DRW-005 TC-1 (the router table top with a section through its opening has every size once; without it the depths are listed), TC-2 (machined first, on the placement alone), TC-3 |
| `section.*` in `tests/core/section_test.cpp` | R-DRW-006 TC-1 to TC-5: the router table top cut through its opening, letters and details, a cut that stays on a hole, a bolt between two plates, which way it looks in third and first angle, what is refused, sections that go with their view, and a saved and reopened project |
| `hidden_depth.*` in `tests/core/section_test.cpp` | R-DRW-007 TC-1: a blind pocket, a plain plate, and the largest of several; dismissed also after a change of the part (C3; after reopening in `section.a_reopened_project_keeps_its_sections`) |
| `HoleTable.*` in `tests/core/hole_table_test.cpp` | R-DRW-008 TC-1, TC-2, C1, C3, C4, C7: the plate with six holes before and after edits, which holes face a view, a picked 0,0, every copy of a pattern, moved and removed |
| `HoleCallout.*`, `SimplifiedThread.*` in the same file | R-DRW-009 TC-1 to TC-3: the five texts, a pattern of four M5 that becomes six M6, a thread from above and cut open |
| `title_block.*` in `tests/core/title_block_test.cpp` | R-DRW-003 TC-1 on `title_block.cpp` alone: each cell from the model, a typed cell kept until cleared, an empty material cell, units and tolerance, the sheet number |
| `hidden_lines.*` in `tests/core/hidden_lines_test.cpp` | The adapter: a block with a blind hole seen from above and the front; no line at the seam of a joined cone |
| `drawing_sheets_test` | R-DRW-001 TC-4 (the type chooses the sheet), TC-5 (the four templates in New sheet, the sheet keeps the one chosen), R-DRW-002 TC-4 (a dragged view stays in line), R-DRW-003 TC-3 (a sheet keeps its lines when reopened) |
| `sheet_dimensions_test` | R-DRW-004 TC-1 and TC-4 in the window; two corners, Esc, dragging, removing, Tab, another edge for a lost one; an import is one step of undo, and a double click opens the size in Model |
| `sheet_sections_test` | Sections and details in the window: three clicks, a point on a hole, twice the scale, what is refused, Esc, changing tools; R-DRW-007 TC-2, the hint and its two buttons |
| `sheet_holes_test` | R-DRW-008 TC-3; hole tables in the window: a click on a view, a chosen view, rows and holes that light up, Tab, dragging, Delete, another 0,0; the table, its tags and the symbols of callouts in the PDF, read back |
| `sheet_pdf_test` | R-XCH-009 TC-1 (sizes of pages and lines), TC-2 (fonts, words, style, dashes, widths at two scales), read back by a reader of its own (`tests/shell/pdf_reader.h`); equal bytes; sections and details; DLG-EXPORT-03 with its states and the ways to it |
| `screens_test`, `appearance_test`, `idle_test` | DLG-EXPORT-03 (four sheets, none, a dimension to review, a file that cannot be written), SCR-DRAW-01 (with sheets, none, a deleted part, with dimensions, a lost dimension, a hole table) and DLG-DRAW-01 (a part, nothing to draw, too large) |
