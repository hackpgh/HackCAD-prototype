---
id: R-XCH-013
title: HackPGH laser profile
status: active
version: pending
rev: 4
page: REQ.XCH
slot: reqs
order: 13
source: [F-XCH-4.AC4, F-XCH-4.C5, SRC-15#p23, SRC-23#p17, SRC-15#p52, F-XCH-4.AC6]
constrained_by: [A-PROF-1, A-XCH-1, A-UI-1]
design: [DLG-EXPORT-02.E3, DLG-EXPORT-02.E5]
requires: [R-XCH-012]
hash: 00d9415e411e
pins: [specification@0.20.9]
refs: [A-PROF-1, A-UI-1, A-XCH-1]
---

C1: A-PROF-1 MUST hold export profiles as data files with a name, the default format, the layer name, colour and line width of cut, score and engrave, and a kerf, and let the space folder add or replace them.
C2: A-PROF-1 MAY ship the profile "HackPGH laser" with DXF as format; layers CUT (red, #FF0000), SCORE (blue, #0000FF) and ENGRAVE (black, #000000); a line width of 0.025 mm; and a kerf of 0.
C3: A-PROF-1 MUST ship the profile "Plain" with the same layer names, all black.
C4: A-XCH-1 MUST propose Cut for outlines and holes, and Engrave for engraved text and sketch lines inside the outline, and let the member change each one.
C5: A-UI-1 MUST remember the member's choices per project, and propose the profile last used.
V1: The mill stand's acrylic panel exports with cuts and engraving on separate layers, without a change by hand.
