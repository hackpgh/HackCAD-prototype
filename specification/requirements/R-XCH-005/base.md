---
id: R-XCH-005
title: 3MF plates and opening the slicer
status: active
version: 0.2.0
rev: 0
page: REQ.XCH
slot: reqs
order: 5
source: [F-XCH-2.AC1, F-XCH-2.AC2, F-XCH-2.AC4, F-XCH-2.C1, F-XCH-2.C3, SRC-19#p24, SRC-24#p24, SRC-16#p18]
constrained_by: [A-XCH-1, A-UI-1, M-PRT-1]
design: [DLG-EXPORT-01.E8, DLG-EXPORT-01.E9, DLG-EXPORT-01.S6, UC-EXPORT-03]
requires: [R-XCH-004]
hash: c2ed9868297f
pins: [specification@0.20.9]
---

C1: A-XCH-1 MUST place each body at its position and orientation on its plate when the project has plates, and side by side without overlap when it has none.
C2: A-XCH-1 MUST write all plates into one file for Bambu Studio, and one file per plate, named `‹project›-plate-‹n›.3mf`, for PrusaSlicer.
C3: A-UI-1 MUST find installed copies of Bambu Studio and PrusaSlicer on each system, and let the member choose a program by hand.
C4: A-UI-1 MUST propose the slicer named by the chosen printer's profile.
C5: A-UI-1 MUST start the slicer with the written files on "Save and open", and only after they are complete.
C6: A-UI-1 MUST keep the saved file and say where it is when the slicer is missing or does not start.
V1: The toaster opens in Bambu Studio with two plates.
<!-- file: TC-1.md -->
---
id: TC-1
title: Plates
verifies: [C1, C2]
---

GoogleTest, core.

**Given** four 20 mm cubes, two on plate 1 at (50, 50) and (100, 50) and two on plate 2 at the same places; and the same cubes without plates.
**When** both are exported for each slicer.
**Then** for Bambu Studio there is one file with two plates of two objects at those positions; for PrusaSlicer two files of two objects; and without plates the four cubes do not overlap.
<!-- file: TC-2.md -->
---
id: TC-2
title: Starting the slicer
verifies: [C3, C4, C5, C6]
---

Qt Test, shell, with a stand-in program that records its arguments.

**Given** the stand-in registered as Bambu Studio, and the Bambu P1S + AMS as the printer.
**When** "Save and open" is clicked; then the stand-in is removed and it is clicked again.
**Then** "Bambu Studio" was proposed; the stand-in got the path of a complete, readable file; the second time the file is saved and the message names its folder and offers "Choose the program…".
<!-- file: TC-M1.md -->
---
id: TC-M1
title: The toaster and the handheld
verifies: [C2, C5]
---

Manual, for release 0.1 and later ones (SRC-24#p24, step 23; SRC-19#p24, step 21).

**Given** the finished toaster and handheld projects, or the stand-ins available at that stage.
**When** each is sent to Bambu Studio, and the handheld also to PrusaSlicer.
**Then** plates, positions, colours and slots equal what HackCAD shows, and a multicolour part can be sliced and printed.
<!-- file: prose.md -->
**Requirement.** If the project has plates, each body is written at its place and orientation on its plate. Without plates, bodies are placed side by side. Bambu Studio gets all plates in one file. PrusaSlicer works with one bed per file here, so it gets one file per plate, such as `flying-toaster-plate-2.3mf` (assumed, to be confirmed with the current PrusaSlicer). HackCAD looks for both programs, proposes the one that matches the chosen printer, and lets the member choose another. "Save and open" starts it with the finished files. If it is missing or does not start, the file is kept and the message says where.

**Rationale.** The plate layout made in HackCAD must not be lost on the way to the slicer (SRC-24#p24, step 23).

**Verification.** GoogleTest on positions, Qt Test with a stand-in slicer, and a manual check.
