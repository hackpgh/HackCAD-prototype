---
id: R-ELEC-020
title: Link a KiCad board
status: active
version: pending
rev: 3
page: REQ.ELEC
slot: reqs
order: 20
source: [F-ELEC-1.C1, F-ELEC-1.C4, F-ELEC-1.AC1, F-ELEC-1.AC2, F-ELEC-1.AC5, SRC-15#p45, SRC-15#p61, SRC-19#p5]
requires: [R-ELEC-011]
constrained_by: [A-XCH-1, A-ELEC-1, A-FILE-1, A-UI-1]
design: [DLG-ELEC-01.E3, DLG-ELEC-01.S3, DLG-ELEC-01.S4, SCR-ELEC-02.S7, SCR-ELEC-04.E1, SCR-ELEC-04.E6, SCR-ELEC-04.S1, SCR-ELEC-04.I1, SCR-ELEC-04.I2]
hash: 6c0e114d3892
pins: [specification@0.21.4]
refs: [A-ELEC-1, A-FILE-1, A-UI-1, A-XCH-1]
---

C1: A-XCH-1 MUST read from a `.kicad_pcb` file the board outline, thickness, number of copper layers, holes, and per footprint its reference, value, position, rotation, side, pads and 3D model path.
C2: A-XCH-1 MUST accept files of the current and the previous major version of KiCad, recognised by the version number in the file against one table in the code, and refuse others with `kicad_version_not_supported` and the version found; these are KiCad 9 and 10.
C3: A-XCH-1 MUST take a component's body from its STEP model when that file is found in the board's folder or in the 3D model folders of an installed KiCad, and otherwise from its courtyard with the library height for the same footprint name or 2 mm, marked as estimated.
C4: A-XCH-1 MUST report as ports the footprints of KiCad's `Connector*` libraries and those whose reference starts with J, when they lie within 3 mm of the outline.
C5: A-XCH-1 MUST read a STEP export as the fallback, taking the largest flat solid as the board, its through holes as holes and the other solids as components.
C6: A-FILE-1 MUST store the link as path (relative to the project when possible), format, SHA-256 content hash and the last loaded board, so that the project opens without the file.
C7: A-ELEC-1 MUST refuse every command that would edit a linked board with the error `linked_read_only`.
C8: A-XCH-1 MUST refuse a damaged file with the line of the first problem and without changing the project.
C9: A-UI-1 MUST show a linked board with the violet chip "Linked · KiCad" with a lock in the tree, on a row of its own under the board, and in the panel, and all editing tools disabled.
V1: `pocket-arcade.kicad_pcb` links with the same outline, holes and parts as in KiCad to within 0.01 mm, and moving a part in HackCAD is refused.
