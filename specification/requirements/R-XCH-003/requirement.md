---
id: R-XCH-003
title: "Export sheet: choose, name and save"
status: active
version: 0.21.1
rev: 2
page: REQ.XCH
slot: reqs
order: 3
source: [F-XCH-1.AC2, F-XCH-1.AC4, F-XCH-1.AC5, F-XCH-1.C2, SRC-16#p18, SRC-15#p51]
constrained_by: [A-UI-1, A-XCH-1]
design: [DLG-EXPORT-01, UC-EXPORT-01, FL-EXPORT-01]
requires: [R-XCH-002, R-VIEW-003]
hash: 8d42d68b0747
pins: [specification@0.20.9]
refs: [A-UI-1, A-XCH-1, R-XCH-009]
---

C1: A-UI-1 MUST open the export sheet with Ctrl/Cmd+E from every workspace but Drawing, where the keys open the PDF options (R-XCH-009), for the selected bodies or, with none selected, every visible body.
C2: A-UI-1 MUST offer only the formats that the selection can give.
C3: A-XCH-1 MUST leave out bodies marked as reference and library parts inserted as Reference, even when selected.
C4: A-UI-1 MUST show a preview with facets, the number of triangles and the file size, and update them within 1 s of a change of quality for 100,000 triangles.
C5: A-UI-1 MUST name files `‹project›-‹body›.‹ext›` and suggest the folder of the last export of this project, or else the project file's folder; a project without a file is `untitled` and suggests the folder of the last project; equal names get `-2`, `-3` and so on in the order of the project, also when they differ only in capital letters, and characters a file name cannot hold become `-`.
C6: A-UI-1 MUST warn, when a printer is chosen, about each body larger than its build volume, with both sizes and "Split for printing"; exporting stays possible.
C7: A-UI-1 MUST ask before replacing files, run the export in the background with "Cancel", and leave no partial file after a cancel or failure: each file is written beside its place first and all take their places together, and what was there comes back when one cannot.
V1: Three selected bodies give three files beside the project.
