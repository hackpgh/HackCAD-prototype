---
id: R-FEAT-027.CR-1
target: R-FEAT-027
kind: correction
version: pending
date: 2026-12-27
issue: "#80"
summary: "as built (#80): drawings on a face, and what a file leaves out"
from: 3d7a0c339592
to: 95306e12b5b0
---

## Clauses

@ C1 edit
~ A-XCH-1 MUST read lines, arcs, circles, ellipses, splines and Bézier paths from SVG and DXF files as exact curves, {+splines above the third degree as eight cubic curves for each span, +}and filled SVG shapes as closed outlines.
@ C8 insert after C7
+ A-UI-1 MUST say under the drawing's width how many texts of the file were left out, and that the file names no unit when it does not.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -13 +13,3 @@
 **Then** at first it is 4.167 in wide; then 6.000 in in both directions (± 0.001), and its centre is the panel's centre; a circle in the file is still a circle.
+
+Automated: core tests `Drawing.an_svg_without_units_has_96_to_the_inch` and `artwork.a_drawing_has_the_typed_width_and_is_in_the_middle_of_the_panel`; shell test `viewport_artwork_test`, `aDroppedDrawing`.
--- a/TC-2.md
+++ b/TC-2.md
@@ -13 +13,3 @@
 **Then** the report says 14 closed and 2 open with their end points; 14 are engraved, then 15.
+
+Automated: core tests `Drawing.open_outlines_are_counted_and_small_gaps_closed` and `artwork.gaps_are_reported_and_small_ones_closed_on_request`.
--- a/TC-3.md
+++ b/TC-3.md
@@ -13 +13,3 @@
 **Then** the first is placed without any network or script activity and is still there after reopening; the others are refused as "no outlines" and "too large".
+
+Automated: core tests `Drawing.scripts_links_and_faulty_files`, `Drawing.damaged_bytes_do_no_harm`, `artwork.a_file_is_read_without_a_project` and `artwork.a_drawing_stays_in_the_project_file`; shell test `viewport_artwork_test`, `filesThatCannotBeUsed`.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: What a drawing leaves out
+verifies: [C8]
+---
+
+Qt Test.
+
+**Given** an SVG drawing without units that has a closed square and one text,
+**when** it is brought onto a face,
+**then** the panel says "1 closed outline · 1 text left out: turn it into paths first · the file names no unit: check the width".
+
+Automated: shell test `viewport_artwork_test`, `whatADrawingLeavesOut`.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,4 @@
-**Requirement.** An SVG or DXF file dropped on a face is placed in its middle at the size stored in the file; typing a width scales it evenly. It can then be dragged and turned. Curves stay exact. The report after the drop says how many outlines are closed and how many open, and Show leads to the ends of an open one. Gaps of up to 0.01 mm can be closed with one click. Open outlines are not raised or sunk. The drawing is stored in the project. A file without outlines, or one that is too large (over 50 MB or 100,000 curves; assumed), is refused with the reason. Scripts and links inside an SVG are ignored. An SVG without units is read at 96 units per inch, as the format defines.
+**Requirement.** An SVG or DXF file dropped on a face is placed in its middle at the size stored in the file; typing a width scales it evenly. It can then be dragged and turned. Curves stay exact. The report after the drop says how many outlines are closed and how many open, and Show leads to the ends of an open one. Gaps of up to 0.01 mm can be closed with one click. Open outlines are not raised or sunk. The drawing is stored in the project. A file without outlines, or one that is too large (over 50 MB or 100,000 curves; assumed), is refused with the reason. Scripts and links inside an SVG are ignored. An SVG without units is read at 96 units per inch, as the format defines (CSS Values 3, https://www.w3.org/TR/css-values-3/, checked 2026-12-27).
+
+**As built (#80).** A drawing may go on any face with Text or Engrave, and an SVG or DXF file that is dropped on a face starts Engrave with it. The file is read on another thread, so the window stays usable. What is left out: text (turn it into paths first; the panel counts it), pictures, clip paths, masks and patterns in SVG; hatches, solids and entities that stand at an angle to the drawing plane in DXF. A white shape over a black one in an SVG is not a hole. A DXF file without units is read in millimetres, which is assumed. Compressed SVG and binary DXF files are refused. An outline that crosses itself is refused when it is raised or sunk, with the reason.
 
```
