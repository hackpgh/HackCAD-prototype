---
title: "Requirements: Import and export"
spec_version: 0.21.2
status: draft
updated: 2026-12-27
page_id: REQ.XCH
---

# Requirements: Import and export

### R-XCH-001 — Write STL files

**Requirement.** STL files are produced by a function with no side effects: the same shapes and options always give the same bytes. Files are binary unless ASCII is asked for. Quality is one of three settings:

| Quality | Largest deviation | Largest angle |
|---|---|---|
| Draft | 0.25 mm | 30° |
| Normal (default) | 0.1 mm | 15° |
| Fine | 0.02 mm | 5° |

Each body gets its own file, or all bodies are merged into one. Positions are those in the project. The numbers are in millimetres or, if chosen, inches. All triangles face outward. The number of triangles and the file size are known before anything is written.

The sources name the presets but not their values; the values above are assumed.

**Rationale.** STL carries no units and no repair information, so size and quality must be right when it is written.

**Verification.** GoogleTest with exact expectations, and an independent mesh checker in CI.

---

### R-XCH-002 — Check that meshes are closed

**Requires:** R-XCH-001

**Requirement.** Before an STL or 3MF file is written, each body's mesh is checked: every edge must be shared by exactly two triangles that face the same way round, and no triangle may be empty. Points closer than 0.001 mm are joined first. A body that fails is named and not written, and its open edges can be shown in the view. The other bodies are still exported.

**Rationale.** Holes in a mesh show up in the slicer or on the printer, when it costs an evening.

**Verification.** GoogleTest, an independent mesh checker in CI, and the corpus of tutorial models.

---

### R-XCH-003 — Export sheet: choose, name and save

**Requires:** R-XCH-002, R-VIEW-003

**Requirement.** Ctrl/Cmd+E opens the export sheet from any workspace. It covers the selected bodies, or every visible body if none is selected. Only formats that fit the selection are offered. Reference parts are never included. A preview shows the facets, the number of triangles and the file size, and follows a change of quality within a second. Files are named after the project and the body, such as `pocket-arcade-Front.stl`, and saved beside the project unless another folder is chosen. If two bodies have the same name, `-2` is added. A body too large for the chosen printer is reported with both sizes and a link to split it, but can still be exported. Existing files are replaced only after a question. Export runs in the background and can be cancelled, and no half-written file is left.

**Rationale.** One predictable way out of the app for every workspace (SRC-16#p18).

**Verification.** Qt Test on the sheet.

---

### R-XCH-004 — Write 3MF with colours and slots

**Requires:** R-XCH-002

**Requirement.** A 3MF file holds one object per body, in millimetres, with its name, filament slot and colour. A body without a slot uses slot 1. A face with its own colour, such as embossed letters, keeps it without becoming a separate object. The slicers paint at most 16 slots, so a face in a higher slot keeps its body's slot, and the export says so. The slots are written the way the chosen slicer (Bambu Studio or PrusaSlicer) reads them, because the two differ. Colours are also written in the standard form for other programs. The file records the project name and app version, but no path or member name.

**Rationale.** The slot for each body and face is what saves members from colouring the model again in the slicer (EX-3, P3-1).

**Verification.** Reading the file back with HackCAD's own reader of the zip and its XML, as a slicer would, and opening it in both slicers. Outside the tests, `unzip -t` and `xmllint` find the archive and every XML part well formed.

---

### R-XCH-005 — 3MF plates and opening the slicer

**Requires:** R-XCH-004

**Requirement.** If the project has plates, each body is written at its place and orientation on its plate. Without plates, bodies are placed side by side. Bambu Studio gets all plates in one file. PrusaSlicer works with one bed per file here, so it gets one file per plate, such as `flying-toaster-plate-2.3mf` (assumed, to be confirmed with the current PrusaSlicer). HackCAD looks for both programs where they are usually installed (the Applications folders on macOS, Program Files on Windows, the program path and Flatpak on Linux), proposes the one that matches the chosen printer, and lets the member choose another. When the model changed after the plates were packed, the plates no longer fit it, so the bodies are placed side by side and the export says the plates are out of date. "Save and open" starts it with the finished files. If it is missing or does not start, the file is kept and the message says where.

**Rationale.** The plate layout made in HackCAD must not be lost on the way to the slicer (SRC-24#p24, step 23).

**Verification.** GoogleTest on positions, Qt Test with a stand-in slicer, and a manual check.

---

### R-XCH-006 — Bring in STEP files

**Requires:** R-APP-004

**Requirement.** STEP files (AP203, AP214 and AP242) come in at true size, whatever units they use. An inch or a degree that is written without its dimensions, as connector makers do, counts too. An assembly becomes one part per distinct product, with names and colours, and each occurrence is placed as in the file. The import is a single step that can be undone, and new features can be built on the part; its original history is not in the file. The geometry is stored in the project, so the original file is no longer needed. A file that cannot be read changes nothing and gives the reason; if only some faces fail, their number is reported and the member decides. Reading happens in the background and can be cancelled. Small gaps are repaired; a body that stays open is marked as a surface.

Until assemblies exist (stage S12), the occurrences are separate bodies at their positions, each with its own "Import" step in the part of its product; the geometry of a product is stored once. After that they become instances. The kept geometry is not trusted either: it is checked in full before the kernel gets it, because somebody who alters it can make a fitting checksum. AP203 is assumed, because many older files use it.

**Rationale.** Members move from Fusion with STEP geometry; their feature history is not needed (EX-2).

**Verification.** GoogleTest with sample files.

---

### R-XCH-007 — Send out STEP files

**Requires:** R-XCH-006

**Requirement.** Parts and assemblies are written as STEP, in the AP242 form by default (default assumed) or AP214, in millimetres and with exact surfaces. A part used several times is written once and placed several times, with names and colours. Reference bodies are left out. A thread that is shown only as a texture becomes a plain cylinder, and the app says so.

**Rationale.** STEP is how a part gets to a machinist or another CAD program without losing precision.

**Verification.** GoogleTest round trips, and opening in another program.

---

### R-XCH-008 — Meshes as references

**Requires:** R-XCH-006

**Requirement.** STL, OBJ and 3MF meshes of up to 2 million triangles (limit assumed) come in as reference bodies. STL and OBJ files do not say which units they use, so the app asks, suggests millimetres and shows the resulting size. A reference is grey and 40 % opaque with a lock icon. It can be moved, hidden and removed, but not cut, joined or filleted; trying gives a reason. Sketches and features can snap to its points (assumed, so that parts can be fitted to it). It is stored in the project, and never exported or listed as something to make, unless the member picks it and exports it alone.

**Rationale.** Members sculpt in Blender and need precise parts that fit the sculpture (SRC-15#p2).

**Verification.** GoogleTest and Qt Test with small meshes.

---

### R-XCH-009 — Drawing sheets to PDF

**Requirement.** Drawing sheets export as PDF with true vector lines. Each page has exactly the size of the sheet: A4, A3, Letter or Tabloid, upright or sideways. Sizes are true to the sheet's scale within 0.1 mm over 100 mm (tolerance assumed). All sheets go into one file in order. Fonts are embedded, so the text is searchable and looks the same everywhere. Dimensions always use the plain Standard style, even for a member who works in the Guided style. The file asks the viewer to print at actual size. Visible edges are solid and hidden ones dashed, with line widths that do not change with the scale.

**Rationale.** Members measure printed plans with a ruler (SRC-15#p52).

**Verification.** CI parses the PDF and measures it; a person measures a print.

The PDF options show the pages before anything is written, so that a member sees the scale and what is left out.

---

### R-XCH-010 — Write DXF files

**Requirement.** A flat face, a sketch or a drawing sheet exports as ASCII DXF, in the 2000 form (the default, assumed) or the older R12. Sizes are in millimetres at true scale, and the header says so. Lines, arcs and circles stay what they are. Splines and ellipses are kept in the 2000 form; in R12, or if chosen, they become short straight pieces within 0.01 mm (assumed). Each operation is on its own layer, with its name and colour from the export profile. A face is laid flat as seen from outside, with its lower left corner at the origin (assumed). Construction lines and references are not exported.

**Rationale.** True arcs give a smooth cut, and a wrong or missing unit is the classic cause of parts cut 25.4 times too large (SRC-15#p52).

**Verification.** GoogleTest, and an independent DXF reader in CI.

**As built (#71).** A face of a body or a sketch is exported; a drawing sheet cannot be yet (C1). The 2000 form carries the tables, block records and objects that AutoCAD 2000 readers expect, with handles, but no paper-space layouts. Each layer has the nearest AutoCAD colour number and the profile's exact colour as a true colour, and the profile's line width as its line weight. The lower left corner at the origin (C6) is that of all exported contours together, after the kerf. A sketch's points, construction lines and projected references are left out; text is not built in sketches yet, so no text is written. Polylines (C4, "when chosen") are the "Polylines" box of DLG-EXPORT-02; they replace only splines and ellipses, while lines, arcs and circles stay what they are.

---

### R-XCH-011 — Write SVG files

**Requirement.** SVG files state their size in millimetres, and one drawing unit is one millimetre, so laser software opens them at true size. Arcs and circles stay arcs and circles; other curves are accurate to 0.01 mm. Each operation (cut, score or engrave) has its own stroke colour and its own named group. Cut and score lines are hairlines with no fill; engraved areas are filled. Every closed outline is one closed path. There is no margin, and letters are written as outlines, so no font is needed.

**Rationale.** Laser software maps colours to power and speed, and many programs assume 72 or 96 units per inch when the size is missing (SRC-15#p52).

**Verification.** GoogleTest with an SVG parser.

**As built (#71).** Each operation's group has its layer name from the profile as ID, made safe for XML, and two operations on the same layer share one group. A circle is written as `circle`, other contours as one `path` each with arcs as `A` commands and other curves as cubic curves. Engraved recesses of a face are filled areas (even-odd, so islands stay open); an engraved open line cannot be filled and is written as a hairline in the engrave colour. Width and height are written with up to six decimals and never as 0.

---

### R-XCH-012 — Check outlines and allow for the cut

**Requires:** R-XCH-010, R-XCH-011

**Requirement.** Before a DXF or SVG file is written, the outlines are checked. Ends at most 0.001 mm apart are joined silently, because that is rounding noise. The check then counts closed and open outlines and shows each gap with its size. "Join" closes gaps under 0.01 mm at once and asks about larger ones. Open lines are exported only after the member confirms. If a kerf (the width of the cut) is given, cut lines move by half of it: outlines outward and holes inward, so that the part comes out at its drawn size. Score and engrave lines do not move. An outline that vanishes or crosses itself because of the kerf must be changed or left out first. Lines that cross or lie on top of each other are reported too, since they would be cut twice. The model itself never changes.

The sources give two limits, 0.001 mm (SRC-15#p52) and 0.01 mm (SRC-16#p19). They apply to different things: the first to silent joining, the second to the Join button.

**Rationale.** An open outline is usually discovered at the laser, after the sheet is ruined.

**Verification.** GoogleTest on prepared outlines, Qt Test on the sheet.

**As built (#71).** Open ends at most 1 mm apart are reported as a gap; ends further apart are taken as a line drawn so on purpose and are not a gap, and each end is paired with its nearest. Left-out contours are not counted, checked or written. Kerf moves only closed contours set to Cut; their corners are rounded with the kerf, as the beam cuts them. The narrowest place of a contour that vanishes or crosses itself is named, such as "Hole 1: the 0.15 mm slot is narrower than the cut." Contours that lie on each other or cross are named under the list but do not stop the export (C7 reports them). Join works on a copy taken from the model; the model and the sketch stay as they are (C8), so the next export starts from the same gaps.

---

### R-XCH-013 — HackPGH laser profile

**Requires:** R-XCH-012

**Requirement.** Export profiles are data files. Each has a default format, the layer name, colour and line width for cut, score and engrave, and a kerf. The space can add or replace them in its shared folder. The shipped "HackPGH laser" profile uses DXF with the layers CUT (red), SCORE (blue) and ENGRAVE (black), hairlines of 0.025 mm and no kerf. "Plain" uses the same names in black. HackCAD proposes Cut for outlines and holes and Engrave for engraved text and inner sketch lines, and the member can change each one. Choices are remembered for the project.

The layer names, colours and line width are assumed: the sources say that the laser expects certain ones, but not which. They must be checked with HackPGH's laser software; changing them is an edit of one data file. The laser profile is a Could item (UF-09).

**Rationale.** In the mill stand tutorial one file holds the cuts and the engraving, and the laser operator should not have to sort them (SRC-23#p17, step 16).

**Verification.** GoogleTest with the panel, and a real cut.

**As built (#71).** The built-in profiles are `data/cutting/hackpgh-laser.json` and `plain.json`; a space adds or replaces them with `.json` files in the `cutting` folder of its shared folder, read on a background thread for a short time, and a faulty file is skipped and named in the profile's tip. Open lines that have a gap are proposed Cut, because they were meant to close; other open lines are proposed Engrave wherever they lie, and engraved recesses of a face Engrave. The choices are kept in the app's settings on this computer, for each project file and each face or sketch, not in the project; the profile of the last cutting file of any project is proposed for a project that has none.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.2 | 2026-12-27 | as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.21.1 | 2026-12-25 | Source: the criterion for face filaments (#354); In Drawing, Ctrl/Cmd+E opens the PDF options (#354); The PDF options as built: this sheet or all, left-out dimensions, no sheet, write failure, ways in (#354) |
| 0.21.0 | 2026-12-25 | as built (#52): 3MF is enabled; One file per body and Units are fixed for 3MF; Open with proposes the printer's slicer and decides the 3MF form; the slicer-missing note names the folder; the 3MF notes (S10); Export 3MF on the Print tab; R-XCH-004 C7 (slots over 16), R-XCH-005 C7 (plates out of date); read back without lib3mf; as built (#70): the PDF options, the ways to them, and Qt's PDF writer; as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes |
| 0.20.18 | 2026-12-22 | as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions; as built (#320 audit): new definition criteria covered by clauses and test cases (F-XCH-4 AC3 AC6 AC7); audit (#320): coverage notes on test cases for modules tested only indirectly |
| 0.20.15 | 2026-12-22 | as built (#71): faces and sketches export, drawing sheets not yet; layers carry the nearest AutoCAD colour and the exact true colour and the line weight; the origin is the lower left of all exported contours after the kerf; Polylines replaces only splines and ellipses; as built (#71): group IDs from the profile's layer names, made safe for XML; circles as circle, other contours one path each; engraved recesses filled even-odd, an engraved open line a hairline; as built (#71): profile files in data/cutting and the space's cutting folder; open lines with a gap proposed Cut, other lines Engrave; choices kept in the app's settings per project and face or sketch; as built (#71): ends at most 1 mm apart are a gap, further apart a line on purpose; left-out contours are not counted; kerf moves only closed Cut contours, corners rounded; overlaps and crossings are named but do not stop the export |
| 0.20.8 | 2026-12-21 | as built (#306): a shape kept as text in the project is read by HackCAD's own checked reader, never by the kernel's; a damaged one makes its step say so and the project opens |
| 0.20.7 | 2026-12-21 | as built (#53): the progress bar stands beside its words; what snaps to a mesh is a sketch's point or line, on the sketch's plane |
| 0.20.6 | 2026-12-21 | as built (#53): STEP in and out with AP242 or AP214, one Import step per occurrence, meshes and STEP parts as references with a lock, a move dialog and hiding, files read in a process of their own, and the viewer modules that the kernel's STEP module loads |
| 0.20.5 | 2026-12-21 | as built (#51): STL export with preview and body checks; 3MF, STEP, sketch and sheet formats and opening in a slicer follow with their own issues |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.1 | 2026-12-25 | Source: the criterion for face filaments (#354); In Drawing, Ctrl/Cmd+E opens the PDF options (#354); The PDF options as built: this sheet or all, left-out dimensions, no sheet, write failure, ways in (#354) |
| 0.21.0 | 2026-12-25 | as built (#52): 3MF is enabled; One file per body and Units are fixed for 3MF; Open with proposes the printer's slicer and decides the 3MF form; the slicer-missing note names the folder; the 3MF notes (S10); Export 3MF on the Print tab; R-XCH-004 C7 (slots over 16), R-XCH-005 C7 (plates out of date); read back without lib3mf; as built (#70): the PDF options, the ways to them, and Qt's PDF writer; as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes |
| 0.20.18 | 2026-12-22 | as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions; as built (#320 audit): new definition criteria covered by clauses and test cases (F-XCH-4 AC3 AC6 AC7); audit (#320): coverage notes on test cases for modules tested only indirectly |
| 0.20.15 | 2026-12-22 | as built (#71): faces and sketches export, drawing sheets not yet; layers carry the nearest AutoCAD colour and the exact true colour and the line weight; the origin is the lower left of all exported contours after the kerf; Polylines replaces only splines and ellipses; as built (#71): group IDs from the profile's layer names, made safe for XML; circles as circle, other contours one path each; engraved recesses filled even-odd, an engraved open line a hairline; as built (#71): profile files in data/cutting and the space's cutting folder; open lines with a gap proposed Cut, other lines Engrave; choices kept in the app's settings per project and face or sketch; as built (#71): ends at most 1 mm apart are a gap, further apart a line on purpose; left-out contours are not counted; kerf moves only closed Cut contours, corners rounded; overlaps and crossings are named but do not stop the export |
| 0.20.8 | 2026-12-21 | as built (#306): a shape kept as text in the project is read by HackCAD's own checked reader, never by the kernel's; a damaged one makes its step say so and the project opens |
| 0.20.7 | 2026-12-21 | as built (#53): the progress bar stands beside its words; what snaps to a mesh is a sketch's point or line, on the sketch's plane |
| 0.20.6 | 2026-12-21 | as built (#53): STEP in and out with AP242 or AP214, one Import step per occurrence, meshes and STEP parts as references with a lock, a move dialog and hiding, files read in a process of their own, and the viewer modules that the kernel's STEP module loads |
| 0.20.5 | 2026-12-21 | as built (#51): STL export with preview and body checks; 3MF, STEP, sketch and sheet formats and opening in a slicer follow with their own issues |
| 0.2.0 | 2026-12-14 | Page created |
