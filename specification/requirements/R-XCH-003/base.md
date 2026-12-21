---
id: R-XCH-003
title: "Export sheet: choose, name and save"
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 3
source: [F-XCH-1.AC2, F-XCH-1.AC4, F-XCH-1.AC5, F-XCH-1.C2, SRC-16#p18, SRC-15#p51]
constrained_by: [A-UI-1, A-XCH-1]
design: [DLG-EXPORT-01, UC-EXPORT-01, FL-EXPORT-01]
requires: [R-XCH-002, R-VIEW-003]
hash: 4497837b4363
pins: [specification@0.19.7]
---

C1: A-UI-1 MUST open the export sheet with Ctrl/Cmd+E from every workspace, for the selected bodies or, with none selected, every visible body.
C2: A-UI-1 MUST offer only the formats that the selection can give.
C3: A-XCH-1 MUST leave out bodies marked as reference and library parts inserted as Reference, even when selected.
C4: A-UI-1 MUST show a preview with facets, the number of triangles and the file size, and update them within 1 s of a change of quality for 100,000 triangles.
C5: A-UI-1 MUST name files `‹project›-‹body›.‹ext›` and suggest the project file's folder; equal names get `-2`, `-3` and so on, and characters a file name cannot hold become `-`.
C6: A-UI-1 MUST warn, when a printer is chosen, about each body larger than its build volume, with both sizes and "Split for printing"; exporting stays possible.
C7: A-UI-1 MUST ask before replacing files, run the export in the background with "Cancel", and leave no partial file after a cancel or failure.
V1: Three selected bodies give three files beside the project.
<!-- file: TC-1.md -->
---
id: TC-1
title: Three bodies, three files
verifies: [C1, C3, C5]
---

Qt Test, shell.

**Given** the saved project `pocket-arcade` with the bodies "Front", "Back", "Lid/A", a second "Back", and a reference body "Pi".
**When** Ctrl/Cmd+E is pressed with nothing selected and "Export" is clicked; then with only "Front" and "Pi" selected.
**Then** the first gives `pocket-arcade-Front.stl`, `pocket-arcade-Back.stl`, `pocket-arcade-Back-2.stl` and `pocket-arcade-Lid-A.stl` beside the project; the second lists one body.
<!-- file: TC-2.md -->
---
id: TC-2
title: Formats, preview and bed
verifies: [C2, C4, C6]
---

Qt Test, shell.

**Given** the Prusa MK4 (250 × 210 × 220 mm) and a body 262 mm long.
**When** the sheet is opened for the body, for a flat face and for a sketch, and the quality goes from Normal to Fine.
**Then** the body offers STL, 3MF and STEP; the face and the sketch offer DXF and SVG; the count rises within 1 s; and a warning names 262 mm and 250 mm, with "Split for printing", while "Export" stays enabled.
<!-- file: TC-3.md -->
---
id: TC-3
title: Replace, cancel, fail
verifies: [C7]
---

Qt Test, shell, with a slow file layer that can fail.

**Given** existing files with the same names.
**When** the export runs and "Keep both" is chosen; a second one is cancelled half-way; a third fails with "disk full".
**Then** the old files are unchanged throughout; the first adds files ending in `-2`; after the other two no new or partial file exists; and the last message names the folder and "disk full".
<!-- file: prose.md -->
**Requirement.** Ctrl/Cmd+E opens the export sheet from any workspace. It covers the selected bodies, or every visible body if none is selected. Only formats that fit the selection are offered. Reference parts are never included. A preview shows the facets, the number of triangles and the file size, and follows a change of quality within a second. Files are named after the project and the body, such as `pocket-arcade-Front.stl`, and saved beside the project unless another folder is chosen. If two bodies have the same name, `-2` is added. A body too large for the chosen printer is reported with both sizes and a link to split it, but can still be exported. Existing files are replaced only after a question. Export runs in the background and can be cancelled, and no half-written file is left.

**Rationale.** One predictable way out of the app for every workspace (SRC-16#p18).

**Verification.** Qt Test on the sheet.
