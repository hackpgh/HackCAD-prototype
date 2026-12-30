---
title: "Requirements: Drawings"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.DRW
---

# Requirements: Drawings

### R-DRW-001 — Sheets, projection and scale

**Requirement.** A sheet is Letter, Tabloid, A4 or A3, in landscape or portrait. It starts with four views: front, top, right and isometric. In third-angle projection the top view sits above the front view and the right view to its right; in first angle they swap to below and left. A flat part with features on its underside (a plate thinner than a quarter of its width) gets top, bottom and isometric views when the template asks for it, as the Woodworking plan and Shop drawing templates do. The scale is the largest standard one at which everything fits with 10 mm to spare: 1:1, 1:2, 1:4, 1:8, 1:16, 1:32 or 1:64 in inches; 2:1, 1:1, 1:2, 1:5, 1:10, 1:20, 1:50 or 1:100 in millimetres. It is written in the title block. A part too big for the smallest scale gets a message naming a larger sheet. Inch projects start with Letter and third angle, millimetre ones with A4 and first angle, unless the project type says otherwise.

**Rationale.** SRC-15#p11 places front, top, right and isometric views, while the router table tutorial (SRC-20#p16) shows top, bottom and isometric: the rule for flat parts satisfies both. Its quarter-width limit, the 10 mm gap and the scale lists are assumed; millimetre scales follow the series of ISO 5455.

**Verification.** GoogleTest for positions and scales; Qt Test for the dialog.

**New sheet.** The dialog offers the four sheets, both projections and the four templates, and shows the scale it picked before Create (C9).

---

### R-DRW-002 — Projected views with hidden lines

**Requires:** R-DRW-001

**Requirement.** Each view shows the edges you would see from that side as solid lines 0.5 mm wide, and the edges hidden behind the part as dashed lines 0.25 mm wide (3 mm dash, 1.5 mm gap on the paper, at any scale). Round edges stay true arcs. Edges where faces blend smoothly into each other are left out, and isometric views leave out hidden lines; both can be turned on per view. Circles get centre marks and cylinders a centre line. Reference bodies are not drawn unless asked for. A dragged view stays lined up with the view it came from; Alt frees it. Only views whose part changed are computed again.

**Rationale.** Hidden lines come from the geometry engine (SRC-15#p52). Line widths and dash lengths are assumed, in the proportions of ISO 128.

**Verification.** GoogleTest on solids with countable edges.

---

### R-DRW-003 — Title block and sheets that follow the model

**Requires:** R-DRW-002

**Requirement.** The title block fills itself in: part name, material, scale, units, general tolerance, the member's name, the date of the last change and "Sheet 1 of 2". The material comes from the part's stock; if unknown, the cell stays empty. A cell the member types over keeps their text until they clear it. The project stores what is on the sheet and where, and works out the lines when needed. After a change to the part, all of its views update in the background, within a second for a 50-feature part. If the part cannot be rebuilt or has been deleted, the sheet keeps its last good picture and says why.

**Rationale.** A drawing that is always true is the point of drawing from a model (SRC-16#p18). The one-second target matches the rebuild budget in SRC-15#p57.

**Verification.** GoogleTest for contents and updates; Qt Test that the window stays responsive.

---

### R-DRW-004 — Dimensions by clicking edges

**Requires:** R-DRW-002

**Requirement.** Click one straight edge for its length, a circle for its diameter, an arc for its radius, two parallel edges or two points for a distance, or two other edges for an angle. The value is that of the real part, at any scale. It stays attached to the same edge when the model changes. If that edge disappears, the dimension turns amber with its last value, and is left out of exports until the member picks another edge or removes it. If the program finds only an edge that is like it, the dimension waits in the same way until the member says that it is still the one. Sheets always use the Standard style, with 3.5 mm text. Numbers are fractions to 1/32 in for woodworking, three decimals for machining, and up to two decimals in millimetres otherwise. Isometric views cannot be dimensioned, because lengths in them are not true.

**Rationale.** Leaving amber dimensions out of exports is assumed: a wrong size on paper is worse than a missing one, and the export says how many were left out. Text height is assumed, from ISO 3098's series.

**Verification.** Qt Test for picking, GoogleTest for values and attachment.

---

### R-DRW-005 — Import model dimensions

**Requires:** R-DRW-004

**Requirement.** One click brings the sizes typed while modelling onto the sheet. Each appears once, in a view where it is seen at true length, and preferably where its edge is visible and not dashed. Labels never overlap each other or a visible edge; lengths stack outside the part, the first 10 mm away and the next ones 8 mm further. Equal holes or corners share one label with a count, such as 4X Ø6. Sizes of machined faces are placed first. What cannot be placed is listed for the member to drag in. Sizes that are only for reference stay in the model. Importing again adds only what is new, and one undo removes an import.

**Rationale.** The imported values are the ones the member typed, so plan and model always agree (SRC-20#p17). Machined features first comes from SRC-22#p19. Distances are assumed, in line with ISO 129-1's practice.

**Verification.** GoogleTest reads the labels' boxes.

---

### R-DRW-006 — Section and detail views on sheets

**Requires:** R-DRW-002

**Requirement.** Click two points across a view, and HackCAD cuts the part along that line and shows the cut. Cut faces are hatched at 45°, 3 mm apart; in an assembly the neighbouring part is hatched the other way. Sections are named A-A, B-B and so on, skipping I, O and Q, and the line on the first view carries the letter and arrows that show where you look from. A detail is a circle drawn on a view; what is inside is shown twice as large, or at a scale the member sets. If the line snaps to a hole's centre, the section moves with the hole. Bolts and shafts cut lengthwise are drawn whole, as is usual. A line that misses the part is refused with a message.

**Rationale.** The section through the bit opening shows slot depth and recess at once (SRC-20#p16). Hatching distance and letters follow common practice (ISO 128); the numbers are assumed.

**Verification.** GoogleTest on the cut outline.

---

### R-DRW-007 — Suggest a section for hidden depths

**Requires:** R-DRW-006

**Requirement.** If a part has a pocket or a blind hole whose depth cannot be seen in any view, the hint bar says "This part has hidden depths" with the buttons "Add a section" and "Not on this sheet". The first starts a section through the largest such feature. The suggestion goes away when a section shows the depth, or when the member clicks the second; on that sheet it does not come back.

**Rationale.** New members may not think of a section (UF-36, SRC-20#p27). This is a Could: it can be left out without harm to other work.

**Verification.** GoogleTest for finding depths, Qt Test for the hint.

---

### R-DRW-008 — Hole table

**Requires:** R-DRW-003

**Requirement.** The hole table lists every hole that opens towards the chosen view: its tag, X and Y, size and depth. Holes of the same size and type share a letter and are numbered, A1, A2, B1, from the smallest size up, then left to right and bottom to top. X and Y are measured from the lower left corner of the part, or another point the member picks; that point is marked 0,0. A hole right through says THRU; a blind tapped hole gives the depth of its thread. Tags stand beside their holes. When a hole moves or changes, its row follows; unchanged holes keep their tags, so notes made in the shop stay valid, and the tag of a hole that is gone is not used again. A view without holes gets a message. Each flat view can have one table; sections, details and isometric views have none.

**Rationale.** MC-3 asks for an automatic hole table (SRC-15#p20). Tag order and columns are assumed.

**Verification.** GoogleTest on a plate with known holes.

---

### R-DRW-009 — Hole and thread callouts

**Requires:** R-DRW-004

**Requirement.** A callout is written from the hole itself, so it cannot be mistyped. Examples:

| Hole | Callout |
|---|---|
| Four plain through holes of 6 mm | `4X ⌀6 THRU` |
| Tapped M5, 10 deep | `M5×0.8 ↧10` |
| 1/4-20 through | `1/4-20 UNC THRU` |
| ⌀6.6 with a ⌀11 counterbore 6 deep | `⌀6.6 THRU` then `⌴⌀11 ↧6` |
| ⌀0.190 in with an 82° countersink for a #10 flat head | `⌀0.190 THRU` then `⌵⌀0.385 × 82°` |
| Two slots 5 wide and 20 long over all, through | `2X 5 × 20 SLOT THRU` |

Equal holes share one callout with a count. Threads are drawn the simplified way: a thin three-quarter circle from above and thin lines from the side. The symbols ⌀ ↧ ⌴ ⌵ travel inside the exported file, so they print anywhere.

**Rationale.** Machinists read these without a legend. The notation is that of ASME Y14.5 and ISO 6410 for threads.

**Verification.** GoogleTest compares text; a capture covers the symbols.

---

### R-DRW-010 — General tolerance block and finish symbols

**Requires:** R-DRW-003, R-MACH-006

**Requirement.** A shop drawing says in its title block how exact the part must be where nothing else is written: "Unless stated: ±0.1 mm, angles ±0.5°", or ±0.005 in for inch drawings. The member can change it for a sheet. Dimensions with their own tolerance or fit keep it. Each face marked as machined carries the finish symbol with its roughness, such as Ra 3.2, once, in a view that shows the face from the side. Removing the mark removes the symbol. A cone, a ball or a slanted face is not a line or a circle in any view, so it gets no symbol; the tool Finish symbol says how many marked faces are without one. Small text on the sheet names the standard of the symbols, so that the shop knows how to read them.

**Rationale.** ±0.1 for machined faces is the value in SRC-22#p19. The inch and angle values are assumed, as common shop defaults. The template for castings, with two tolerances, is in R-MACH-009.

**Verification.** GoogleTest on the sheet's contents.

---

### R-DRW-011 — Datums and basic geometric tolerances

**Requires:** R-DRW-004

**Requirement.** A face, or the axis of a hole or shaft, can be a datum, labelled A, B, C and so on (I, O and Q are skipped). Six geometric tolerances are offered: flatness and circularity, which stand alone, and perpendicularity, parallelism, position and runout, which need at least one datum. Only those that make sense for the picked face can be chosen. The frame shows the symbol, the value (with ⌀ when an axis is meant) and up to three datum letters. The value must be more than zero. A frame that could not be measured is refused with a sentence that says why: perpendicularity to a datum the face is not square to, or a runout with a flat first datum. Small text on the sheet names the standard. If the face or a datum disappears, the frame turns amber and is left out of exports until it is repaired.

**Rationale.** MC-4 asks for "basic GD&T symbols" and is a Should; the set of six is assumed. Symbols and frames follow ASME Y14.5 (edition of 2018); ISO 1101 uses the same symbols for these six.

**Verification.** GoogleTest for the rules; Qt Test for the panel.

---

### R-DRW-012 — Add a view to a sheet

**Requires:** R-DRW-002, R-DRW-003

**Requirement.** "Add view" on the toolbar of Drawing lists the six sides and the isometric view. The outline follows the pointer and lines itself up with the view it belongs beside: in third angle a left view goes to the left of the front view, in first angle to its right. Alt places it anywhere. The new view has the sheet's scale, follows the part like the others, takes dimensions, and one undo removes it. A view that was deleted comes back this way.

**Rationale.** A new sheet starts with four views. A part with something on its back or underside needs more, and until now a deleted view could only be brought back with undo (SRC-45).

**Verification.** GoogleTest for lines and places; Qt Test for the menu and the click.

---

### R-DRW-013 — Notes on a sheet

**Requires:** R-DRW-004, R-XCH-009

**Requirement.** "Note" puts text on the sheet: click the paper and type, or click an edge first to have an arrow point at it. A note can have several lines. It is as large as the text of the dimensions, whatever the scale. The arrow stays on its edge when the part changes; if the edge is gone, the note turns amber like a dimension that lost its edge. Notes are printed and exported, except amber ones, which are counted in the export dialog. Double-click changes a note, a drag moves it.

**Rationale.** "Break sharp edges" or "Glue this side" is on nearly every shop drawing, and no dimension says it (SRC-45). The limit of 1,000 characters is assumed.

**Verification.** GoogleTest for storage and the PDF; Qt Test for typing and dragging.

---

### R-DRW-014 — Pictures of the sheets in the sheet list

**Requires:** R-DRW-003

**Requirement.** The list on the left of the Drawing workspace shows a small picture of every sheet with its name and paper size. After a change it is redrawn within two seconds, in the background. A sheet that did not change is not drawn again.

**Rationale.** With several sheets a name alone does not say which is which (SRC-45). The times are assumed.

**Verification.** Qt Test.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#87): what gets no symbol and that the tool says so, which frames are refused, the diameter sign for every axis, and the standard named on the sheet; as built (#86): the depth of a blind tapped hole is that of its thread |
| 0.21.1 | 2026-12-25 | Test case for one table per flat view; source of the origin and tag criterion (#354) |
| 0.21.0 | 2026-12-25 | as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes; as built (#68): a dimension whose edge is only likely the same keeps its last value and waits for the member (C8, TC-5); as built (#69): where the section view starts and which way its offset goes, picking a face, what the chip and Done do; how Section and Detail are placed on a sheet, which way a section looks, what is refused, what goes with a removed view, and the two answers to the hint on hidden depths; as built (#72): hole tables in the window, their tags and point 0,0, and the symbols of callouts; callouts of slotted holes (#344, SRC-45); as built (#69): the two answers to the hint on hidden depths, what counts as a hidden depth, and that the chip of a section opens its panel; New R-DRW-013: Notes on a sheet; New R-DRW-014: Pictures of the sheets in the sheet list; New R-DRW-012: Add a view to a sheet |
| 0.20.18 | 2026-12-22 | audit (#320): coverage notes on test cases for modules tested only indirectly; as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.14 | 2026-12-22 | as built (#67): R-DRW-001 TC-2 is made on Tabloid with a recess below, since on Letter the plate's views fit only at 1:8; SCR-DRAW-01 E2 lists sheets with their paper size and Delete sheet in a column beside the sheet, E7 also turns tangent edges and reference bodies on and off with the scales of the document's units, I3's hint; DLG-DRAW-01 S2 names the smallest scale of the units and offers Use <larger sheet> |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.1 | 2026-12-25 | Test case for one table per flat view; source of the origin and tag criterion (#354) |
| 0.21.0 | 2026-12-25 | as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes; as built (#68): a dimension whose edge is only likely the same keeps its last value and waits for the member (C8, TC-5); as built (#69): where the section view starts and which way its offset goes, picking a face, what the chip and Done do; how Section and Detail are placed on a sheet, which way a section looks, what is refused, what goes with a removed view, and the two answers to the hint on hidden depths; as built (#72): hole tables in the window, their tags and point 0,0, and the symbols of callouts; callouts of slotted holes (#344, SRC-45); as built (#69): the two answers to the hint on hidden depths, what counts as a hidden depth, and that the chip of a section opens its panel; New R-DRW-013: Notes on a sheet; New R-DRW-014: Pictures of the sheets in the sheet list; New R-DRW-012: Add a view to a sheet |
| 0.20.18 | 2026-12-22 | audit (#320): coverage notes on test cases for modules tested only indirectly; as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.14 | 2026-12-22 | as built (#67): R-DRW-001 TC-2 is made on Tabloid with a recess below, since on Letter the plate's views fit only at 1:8; SCR-DRAW-01 E2 lists sheets with their paper size and Delete sheet in a column beside the sheet, E7 also turns tangent edges and reference bodies on and off with the scales of the document's units, I3's hint; DLG-DRAW-01 S2 names the smallest scale of the units and offers Use <larger sheet> |
| 0.2.0 | 2026-12-14 | Page created |
