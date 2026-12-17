---
id: R-FAB-003
title: Export by process
status: active
version: 0.2.0
rev: 0
page: REQ.FAB
slot: reqs
order: 3
source: [F-FAB-1.C3, F-FAB-1.AC2, F-FAB-1.AC3]
constrained_by: [A-XCH-1, A-UI-1, M-BODY-1]
design: [SCR-WOOD-09.E4, SCR-WOOD-09.S3, SCR-WOOD-09.I3]
requires: [R-FAB-002]
hash: 96138dee43f1
pins: [specification@0.10.15]
---

C1: A-XCH-1 MUST group the bodies to be made by process, in the order cut, laser, print, cnc, cast, and add a group Electronics when the project has a wiring list or a board.
C2: A-XCH-1 MUST write each group into its own folder, named after the process, inside a folder with the project's name at the place the member chooses.
C3: A-XCH-1 MUST write these files by default: cut, the cut list as CSV and the plans as PDF; laser, one DXF per sheet stock; print, one 3MF; cast, the pattern's 3MF; cnc, a STEP file per part; Electronics, the wiring list.
C4: A-XCH-1 MUST list a group whose files cannot be written yet, with the reason, and write the others.
C5: A-XCH-1 MUST ask before replacing an existing folder, and leave other files in it untouched.
C6: A-UI-1 MUST show every group with the number of its bodies, their names and its files before anything is written.
V1: The mill stand gives its four folders with the right parts in each, and a failing group does not stop the rest.
