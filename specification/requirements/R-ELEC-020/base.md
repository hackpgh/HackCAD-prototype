---
id: R-ELEC-020
title: Link a KiCad board
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 20
source: [F-ELEC-1.C1, F-ELEC-1.C4, F-ELEC-1.AC1, F-ELEC-1.AC2, F-ELEC-1.AC5, SRC-15#p45, SRC-15#p61, SRC-19#p5]
requires: [R-ELEC-011]
constrained_by: [A-XCH-1, A-ELEC-1, A-FILE-1, A-UI-1]
design: [DLG-ELEC-01.E3, DLG-ELEC-01.S3, DLG-ELEC-01.S4, SCR-ELEC-02.S7, SCR-ELEC-04.E1, SCR-ELEC-04.E6, SCR-ELEC-04.S1, SCR-ELEC-04.I1, SCR-ELEC-04.I2]
hash: 229c62945387
pins: [specification@0.21.4]
---

C1: A-XCH-1 MUST read from a `.kicad_pcb` file the board outline, thickness, number of copper layers, holes, and per footprint its reference, value, position, rotation, side, pads and 3D model path.
C2: A-XCH-1 MUST accept files of the current and the previous major version of KiCad, recognised by the version number in the file against one table in the code, and refuse others with `kicad_version_not_supported` and the version found.
C3: A-XCH-1 MUST take a component's body from its STEP model when that file is found, and otherwise from its courtyard with the library height for the same footprint name or 2 mm, marked as estimated.
C4: A-XCH-1 MUST report as ports the footprints of KiCad's `Connector*` libraries and those whose reference starts with J, when they lie within 3 mm of the outline.
C5: A-XCH-1 MUST read a STEP export as the fallback, taking the largest flat solid as the board, its through holes as holes and the other solids as components.
C6: A-FILE-1 MUST store the link as path (relative to the project when possible), format, SHA-256 content hash and the last loaded board, so that the project opens without the file.
C7: A-ELEC-1 MUST refuse every command that would edit a linked board with the error `linked_read_only`.
C8: A-XCH-1 MUST refuse a damaged file with the line of the first problem and without changing the project.
C9: A-UI-1 MUST show a linked board with a lock, the violet chip "Linked · KiCad" in the tree and panel, and all editing tools disabled.
V1: `pocket-arcade.kicad_pcb` links with the same outline, holes and parts as in KiCad to within 0.01 mm, and moving a part in HackCAD is refused.
<!-- file: TC-1.md -->
---
id: TC-1
title: Both KiCad versions
verifies: [C1, C2, C4]
---

GoogleTest.
Given sample boards saved by each of the two supported major versions with a 220 × 88 mm outline, 4 mounting holes, 12 footprints (2 on the bottom) and a USB-C connector J1 at the edge, when they are read, then outline, holes and footprint positions match the values written in the test to within 0.01 mm, 2 footprints are on the bottom, and J1 is a port.
Given the same file with a version number of an older major, then the result is `kicad_version_not_supported` and names it.
<!-- file: TC-2.md -->
---
id: TC-2
title: Bodies and the STEP fallback
verifies: [C3, C5]
---

GoogleTest.
Given a footprint whose STEP model is present, then its body has that model's volume; without the file its height is 2 mm and marked as estimated.
Given a STEP file with a 100 × 70 × 1.6 mm plate with 4 holes and 3 boxes on it, then the board has 4 holes and 3 components.
<!-- file: TC-3.md -->
---
id: TC-3
title: Stored link, and damage
verifies: [C6, C7, C8]
---

GoogleTest.
Given a project with a linked board, when it is saved, the KiCad file deleted and the project opened, then the board is there with the same parts.
When a move of a part of the linked board is sent, then the result is `linked_read_only`.
Given a file cut off in the middle, then linking is refused with a line number and the project has no new item.
<!-- file: TC-4.md -->
---
id: TC-4
title: Link on screen (S6 step 2b)
verifies: [C9]
---

Qt Test.
Given an Electronics project, when Board, Link a KiCad file and `pocket-arcade.kicad_pcb` are chosen, then the tree shows the board with the chip "Linked · KiCad", History has Board (linked), Route and Place part are disabled, and dragging a part shows the sentence with Make a copy.
<!-- file: prose.md -->
**Requirement.** Choosing Link a KiCad file reads a `.kicad_pcb` file and adds it as a read-only board: outline, thickness, holes, parts with position, rotation and side, and the connectors at the edge as ports. It uses the same common form as a drawn board, so cases and assemblies treat them alike.

- Files of the current and the previous major KiCad version are read. Other versions are refused with the version found and the advice to link a STEP export.
- A part's body is its STEP model if that file is on the computer. Otherwise it is a box from its courtyard, with a height from HackCAD's library or 2 mm, marked "estimated".
- From a STEP export, the largest flat solid is the board, its through holes are the holes and the other solids are the parts.
- The project remembers the path, a content hash and the last loaded board. It therefore opens on a computer that does not have the KiCad file.
- A damaged file is refused and nothing is added.

The board has a lock and a violet chip "Linked · KiCad". Any attempt to edit it answers "This board comes from KiCad. Change it there, or click Make a copy."

**Rationale.** Members who order factory boards use KiCad, and its file format changes between versions, so support is limited to two and STEP is the fallback (SRC-15#p61). The reader is written in the project: the format is plain text, and only a small part of it is needed. The chip is violet as in SRC-19#p5, although SRC-16#p9 keeps violet for reference overlays only. The 2 mm height and 3 mm edge distance are assumed.

**Verification.** Core tests read sample files of both versions, a STEP export and broken files. A shell test links the handheld board as in step 2b.
