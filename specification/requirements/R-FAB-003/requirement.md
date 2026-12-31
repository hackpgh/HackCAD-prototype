---
id: R-FAB-003
title: Export by process
status: active
version: pending
rev: 4
page: REQ.FAB
slot: reqs
order: 3
source: [F-FAB-1.C3, F-FAB-1.AC2, F-FAB-1.AC3]
constrained_by: [A-XCH-1, A-UI-1, M-BODY-1]
design: [SCR-WOOD-09.E4, SCR-WOOD-09.E5, SCR-WOOD-09.S3, SCR-WOOD-09.S5, SCR-WOOD-09.S6, SCR-WOOD-09.S7, SCR-WOOD-09.S8, SCR-WOOD-09.I3, SCR-WOOD-09.I4]
requires: [R-FAB-002]
hash: a6b4b3f41ab3
pins: [specification@0.21.1]
refs: [A-UI-1, A-XCH-1, R-ASM-010]
---

C1: A-XCH-1 MUST group the bodies to be made by process, in the order cut, laser, print, cnc, cast, and add a group Electronics when the project has a wiring list or a board.
C2: A-XCH-1 MUST write each group into its own folder, named after the process, cut, laser, print, cnc, cast or electronics, inside a folder with the project's name at the place the member chooses.
C3: A-XCH-1 MUST write these files by default: cut, the cut list as CSV and the plans as PDF; laser, one DXF per sheet stock, with each part as often as it is placed, by the count of R-ASM-010, and at least once, side by side at true size and 5 mm apart, named after the stock or, without one, after the measured thickness ("6 mm sheet.dxf"); print, one 3MF; cast, the pattern's 3MF; cnc, a STEP file per part; Electronics, the wiring list.
C4: A-XCH-1 MUST list a group whose files cannot be written yet, with the reason, and write the others.
C5: A-XCH-1 MUST ask before writing into a folder of the project's name that exists, then replace only files of the same names, and leave every other file in it untouched.
C6: A-UI-1 MUST show every group with the number of parts to make, their names, its files, and the drawn parts that are not placed in Assembly while others are, before anything is written.
C7: A-XCH-1 MUST make every file in memory before it writes the first, stop without a trace while it makes them, and write the files of one group all or none.
C8: A-UI-1 MUST use the folder and the quality of the project's last export, and write the 3MF for the slicer of the project's printer.
V1: The mill stand gives its four folders with the right parts in each, and a failing group does not stop the rest.
