---
id: R-XCH-013
title: HackPGH laser profile
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 13
source: [F-XCH-4.AC4, F-XCH-4.C5, SRC-15#p23, SRC-23#p17, SRC-15#p52]
constrained_by: [A-PROF-1, A-XCH-1, A-UI-1]
design: [DLG-EXPORT-02.E3, DLG-EXPORT-02.E5]
requires: [R-XCH-012]
hash: 738e6e3b1e2f
pins: [specification@0.20.9]
---

C1: A-PROF-1 MUST hold export profiles as data files with a name, the default format, the layer name, colour and line width of cut, score and engrave, and a kerf, and let the space folder add or replace them.
C2: A-PROF-1 MAY ship the profile "HackPGH laser" with DXF as format; layers CUT (red, #FF0000), SCORE (blue, #0000FF) and ENGRAVE (black, #000000); a line width of 0.025 mm; and a kerf of 0.
C3: A-PROF-1 MUST ship the profile "Plain" with the same layer names, all black.
C4: A-XCH-1 MUST propose Cut for outlines and holes, and Engrave for engraved text and sketch lines inside the outline, and let the member change each one.
C5: A-UI-1 MUST remember the member's choices per project, and propose the profile last used.
V1: The mill stand's acrylic panel exports with cuts and engraving on separate layers, without a change by hand.
<!-- file: TC-1.md -->
---
id: TC-1
title: The acrylic panel
verifies: [C1, C2, C3, C4]
---

GoogleTest, core (SRC-23#p17, step 16).

**Given** a panel with an outline, five holes and three engraved labels.
**When** it is exported with "HackPGH laser" without any change; with "Plain"; and with a space profile that names the cut layer `C00`.
**Then** the first is one DXF with 6 closed contours on CUT in red and all label outlines on ENGRAVE in black; the second has the same layers in black; and the third uses `C00`.
<!-- file: TC-2.md -->
---
id: TC-2
title: Choices are kept
verifies: [C4, C5]
---

Qt Test, shell.

**Given** the panel in the cutting file sheet.
**When** one label is set to Score, the file is exported, the app is restarted, and the sheet is opened again.
**Then** the same label is Score, the profile is "HackPGH laser", and the file had that label on SCORE.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: On the laser
verifies: [C2]
---

Manual at HackPGH, before release 0.2.

**Given** the exported file.
**When** it is opened in the laser's software and cut in acrylic.
**Then** cuts and engraving get their settings from the layers without editing, and the panel measures its drawn size within 0.3 mm.
<!-- file: prose.md -->
**Requirement.** Export profiles are data files. Each has a default format, the layer name, colour and line width for cut, score and engrave, and a kerf. The space can add or replace them in its shared folder. The shipped "HackPGH laser" profile uses DXF with the layers CUT (red), SCORE (blue) and ENGRAVE (black), hairlines of 0.025 mm and no kerf. "Plain" uses the same names in black. HackCAD proposes Cut for outlines and holes and Engrave for engraved text and inner sketch lines, and the member can change each one. Choices are remembered for the project.

The layer names, colours and line width are assumed: the sources say that the laser expects certain ones, but not which. They must be checked with HackPGH's laser software; changing them is an edit of one data file. The laser profile is a Could item (UF-09).

**Rationale.** In the mill stand tutorial one file holds the cuts and the engraving, and the laser operator should not have to sort them (SRC-23#p17, step 16).

**Verification.** GoogleTest with the panel, and a real cut.
