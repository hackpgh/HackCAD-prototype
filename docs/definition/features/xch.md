---
title: "Features: Import and export"
def_version: 0.12.1
status: draft
updated: 2026-12-25
page_id: FEAT.XCH
---

# Features: Import and export

### F-XCH-1 — STL export

**Requires:** F-FEAT-1, F-PRT-1, F-VIEW-1

**Problem.** Prints fail because of holes in the mesh, the wrong scale or facets that are too coarse, and members find out only in the slicer or on the printer.

**Change.** Bodies, parts or whole assemblies export as STL, with one file per body by default or everything merged. Quality is Draft, Normal or Fine, with the triangle count and file size shown before saving. The file can be in millimetres or inches. Every body is checked to be closed before it is written, reference parts are left out, and a body too large for the chosen printer is reported with a way to split it. Files are saved beside the project and named after their bodies.

**Done when.** A 20 mm cube gives a closed mesh of 12 triangles and 8,000 mm³; three bodies give three named files; every tutorial model exports as a closed mesh; and a body that overflows the bed is reported first.

**F-XCH-1.UC-1 — Export parts for printing**

**Actor:** Member with a printer. **Precondition:** The project has at least one finished body.

**Goal:** Get files the slicer opens at the right size without repairs.

**Outcome:** One closed mesh file per chosen body, beside the project.

**F-XCH-1.UC-2 — Find out that a part does not fit**

**Actor:** Member. **Precondition:** A printer is chosen and one body is larger than its bed.

**Goal:** Learn this before slicing.

**Outcome:** The member knows which body is too large and can go on to split it.

### F-XCH-2 — 3MF with colours and plates

**Requires:** F-XCH-1, F-PRT-2, F-PRT-3

**Problem.** With an STL, colours and plate layouts have to be set again by hand in the slicer every time the part changes.

**Change.** A 3MF file carries everything together: the bodies, the colour and filament slot of each body or face, and the position of each body on its plate. Bambu Studio gets one file with every plate, PrusaSlicer one file for each plate. It works with PrusaSlicer and Bambu Studio, the slicers members already use. Exporting can open the file in the chosen slicer straight away. If that slicer is not found, the file is still saved and the member is told where.

**Done when.** The flying toaster opens in Bambu Studio with two plates and four slots assigned; the handheld opens in either slicer with bodies, layout and colours in place; and an embossed word keeps its own colour without being a separate part.

**F-XCH-2.UC-1 — Send a multicolour print to the slicer**

**Actor:** Member with a multi-filament printer. **Precondition:** Bodies have filament slots and are laid out on plates.

**Goal:** Slice without setting anything again.

**Outcome:** The slicer shows the same bodies, colours, slots and plates as HackCAD.

### F-XCH-3 — STEP import/export; mesh references

**Requires:** F-FEAT-1, F-XCH-1

**Problem.** Members have years of parts in Fusion and sculpted shapes in Blender. Leaving those behind would keep them from changing tools.

**Change.** STEP parts and assemblies can be brought in and sent out with exact geometry, names and positions, at true size whatever units the file uses. An imported body can be cut, filleted and extended like any other, but the history of how it was made is not in a STEP file, so it arrives as a single step. STL, OBJ and 3MF meshes come in as references: members fit precise parts around them, and they are never exported or listed as something to make. A file that cannot be read changes nothing and gives the reason.

**Done when.** A part sent out and brought back has the same volume (within 0.001 %, assumed) and number of faces; an inch file is the right size in a millimetre project; an assembly keeps its names and positions; and a mesh reference never appears in an export or parts list.

**F-XCH-3.UC-1 — Move a part from Fusion**

**Actor:** Member leaving Fusion. **Precondition:** The part was saved as a STEP file.

**Goal:** Keep using and changing the part in HackCAD.

**Outcome:** The part is in the project at true size and can be modified.

**F-XCH-3.UC-2 — Fit a bracket to a sculpted shape**

**Actor:** Member who models in Blender. **Precondition:** The sculpted shape was saved as an STL, OBJ or 3MF file.

**Goal:** Design a precise part that fits it.

**Outcome:** The new part is shaped around the reference, and only the new part is exported.

### F-XCH-4 — DXF, SVG and PDF export

**Requires:** F-FEAT-1, F-SKT-2, F-DRW-1

**Problem.** Wrong scale, open outlines and mixed-up cut and engrave lines cause most failed laser and CNC jobs. Paper plans printed at the wrong scale waste lumber.

**Change.** A flat face, a sketch or a drawing sheet exports as DXF or SVG at true size. Circles and arcs stay true in DXF. Cut, score and engrave lines are kept on separate layers or in separate colours. Before writing, HackCAD checks the outline, shows any gap and can allow for the width of the cut. The HackPGH laser profile presets the layer names and colours that the laser expects. Drawing sheets export as vector PDF at true scale, with several pages and embedded fonts, and always in the plain drafting style.

**Done when.** A 100 mm line measures 100 mm in all three formats; a 1:4 sheet prints at 1:4; a gap in an outline is shown before the file is written; and the mill stand's acrylic panel gives one DXF with cuts and engraving on separate layers.

**F-XCH-4.UC-1 — Cut a panel on the laser**

**Actor:** Member. **Precondition:** A flat panel has an outline, holes and engraved labels.

**Goal:** Get a file the laser software cuts and engraves correctly at true size.

**Outcome:** One file with closed outlines, with cuts and engraving kept apart.

**F-XCH-4.UC-2 — Print a plan for the shop**

**Actor:** Member. **Precondition:** A drawing sheet exists.

**Goal:** Print a plan that can be measured with a ruler.

**Outcome:** A PDF at the scale named on the sheet, readable on any computer.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.1 | 2026-12-25 | AC8 from the built PDF export of drawing sheets (#354); C1, AC2, AC5 as built: one file for Bambu Studio, one per plate for PrusaSlicer, face colours in slots 1 to 16; requires the slots and the plates (#354) |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.11.1 | 2026-12-21 | as built: printer profiles and bed check (#48), STL export sheet (#51), STEP exchange, mesh references and damaged stored shapes (#53, #306); criteria made measurable (#307) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.11.1 | 2026-12-21 | as built: printer profiles and bed check (#48), STL export sheet (#51), STEP exchange, mesh references and damaged stored shapes (#53, #306); criteria made measurable (#307) |
| 0.2.0 | 2026-12-14 | Page created |
