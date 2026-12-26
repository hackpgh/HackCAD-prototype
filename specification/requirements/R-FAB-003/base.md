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
pins: [specification@0.21.1]
---

C1: A-XCH-1 MUST group the bodies to be made by process, in the order cut, laser, print, cnc, cast, and add a group Electronics when the project has a wiring list or a board.
C2: A-XCH-1 MUST write each group into its own folder, named after the process, inside a folder with the project's name at the place the member chooses.
C3: A-XCH-1 MUST write these files by default: cut, the cut list as CSV and the plans as PDF; laser, one DXF per sheet stock; print, one 3MF; cast, the pattern's 3MF; cnc, a STEP file per part; Electronics, the wiring list.
C4: A-XCH-1 MUST list a group whose files cannot be written yet, with the reason, and write the others.
C5: A-XCH-1 MUST ask before replacing an existing folder, and leave other files in it untouched.
C6: A-UI-1 MUST show every group with the number of its bodies, their names and its files before anything is written.
V1: The mill stand gives its four folders with the right parts in each, and a failing group does not stop the rest.
<!-- file: TC-1.md -->
---
id: TC-1
title: The mill stand's folders
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** a project `mill-stand` with 12 cut bodies, 1 laser body from 1/8 in acrylic, 3 print bodies, a ref body, bought parts and a wiring list, with stand-ins for the exporters that do not exist yet,
**when** exported by process into an empty folder,
**then** `mill-stand` has exactly the folders cut, laser, print and electronics; print has one 3MF with 3 bodies and laser one DXF with 1 outline.
<!-- file: TC-2.md -->
---
id: TC-2
title: One group fails
verifies: [C4, C5]
---

GoogleTest.

**Given** the same project with an open contour on the laser body, and an existing `mill-stand` folder that also holds `notes.txt`,
**when** exported and the replacement confirmed,
**then** cut, print and electronics are written, laser is reported with "open contour", and `notes.txt` is still there; without the confirmation nothing is written.
<!-- file: TC-3.md -->
---
id: TC-3
title: Seen before it is written
verifies: [C6]
---

Qt Test.

**Given** the mill stand,
**when** Export ▸ By process opens,
**then** four rows show 12, 1 and 3 parts and 1 list with their file names, and the disk is unchanged.
<!-- file: prose.md -->
**Requirement.** Export by process shows one row per way of making things, with the number of parts and the files it will write. Export all then makes a folder with the project's name, and inside it one folder per process: the cut list (CSV) and the plans (PDF) for cut parts, one DXF per sheet material for the laser, one 3MF for the printer, the pattern's 3MF for castings, a STEP file per CNC part, and the wiring list for electronics. If one group cannot be written, it says why and the others are written. An existing folder is replaced only after asking, and files HackCAD did not make are left alone.

**Rationale.** The example is the mill stand (SRC-23#p17): Cut, Laser, Print and Electronics in a folder `mill-stand`. The files for cast and CNC groups are not in that example and are assumed; G-code comes from the CAM workspace. Each format is written by its own exporter, so a group is listed as "nothing to write yet" until its exporter exists.

**Verification.** GoogleTest on the folder; Qt Test on the list. Exporters that are not built yet (cut list, plans, wiring list) are replaced by stand-ins that write a marked file.
