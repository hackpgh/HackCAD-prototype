---
id: R-ELEC-008
title: Board outline, layers and parts
status: active
version: pending
rev: 1
page: REQ.ELEC
slot: reqs
order: 8
source: [F-ELEC-2.C1, F-ELEC-2.C9, F-ELEC-2.AC1, F-ELEC-2.AC2, SRC-19#p6, SRC-19#p7, SRC-19#p8]
requires: [R-ELEC-001]
constrained_by: [A-ELEC-1, A-LIB-1, A-UI-1]
design: [DLG-ELEC-01.E2, DLG-ELEC-01.I2, SCR-ELEC-02.E2, SCR-ELEC-02.E3, SCR-ELEC-02.E4, SCR-ELEC-02.E5, SCR-ELEC-02.S1, SCR-ELEC-02.I1, SCR-ELEC-02.I2, SCR-ELEC-02.I3, SCR-ELEC-02.A1]
hash: 9f7d221f7142
pins: [specification@0.21.3]
refs: [A-ELEC-1, A-LIB-1, A-UI-1]
---

C1: A-ELEC-1 MUST create a milled board with an outline, one or two copper layers, two silkscreen layers, one drill layer and a thickness of 1.6 mm unless another is given, put the copper of a board with one copper layer on the bottom, and refuse more than two copper layers.
C2: A-ELEC-1 MUST accept as outline a rectangle with a corner radius from 0 to half its shorter side, or one closed sketch profile, and refuse others with `outline_not_valid`.
C3: A-ELEC-1 MUST place each part by the middle of its body, or a control by the middle of its shaft or lever, at X and Y from the board's centre, with a rotation and the side top or bottom, exact to 0.001 mm.
C4: A-LIB-1 MUST give each electronic library part a footprint with pad positions, pad sizes, drill sizes, outline on the silkscreen, pin numbers and pin names.
C5: A-ELEC-1 MUST mirror the footprint of a part on the bottom side left to right and put its surface pads on the bottom copper.
C6: A-ELEC-1 MUST turn a library connector to face outward and put its edge on the outline when its middle is dropped within 3 mm of the outline.
C7: A-ELEC-1 MUST refuse a via on a board with one copper layer.
C8: A-ELEC-1 MUST keep areas marked as keep-out free of traces, vias and pads, and report those that are inside as design errors.
C9: A-UI-1 MUST take width, height and corner radius while the outline is dragged, moving to the next field with Tab, and give a new board the fabrication process CNC.
C10: A-UI-1 MUST show dashed guides when the centre of a dragged part lines up within 0.5 mm with another part's centre, and snap to them.
C11: A-LIB-1 MUST ship electronic parts on the shelves Boards, Components, Controls and Power whose sizes come from the maker's data sheet, name that source with the date it was checked, and say which sizes are HackCAD's own.
V1: A 220 × 88 mm board with 22 mm corners has an area of 18,944.5 mm² and a stick typed at X −92, Y 22 is exactly there.
