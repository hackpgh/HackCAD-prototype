---
id: R-ELEC-022
title: Make a copy of a linked board
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 22
source: [F-ELEC-1.C5, F-ELEC-1.AC6, SRC-19#p5]
requires: [R-ELEC-020, R-ELEC-010]
constrained_by: [A-ELEC-1, A-XCH-1, A-UI-1]
design: [SCR-ELEC-04.E4, SCR-ELEC-04.S5, SCR-ELEC-04.I3]
hash: c3582a00dc3e
pins: [specification@0.21.4]
---

C1: A-ELEC-1 MUST create from a linked `.kicad_pcb` board with one or two copper layers an editable board with its outline, holes, parts, nets, traces and vias, as one undoable command.
C2: A-ELEC-1 MUST keep the linked board, and leave the copy unchanged when the KiCad file changes later.
C3: A-ELEC-1 MUST refuse a copy of a board with more than two copper layers with `too_many_layers` and the number found.
C4: A-ELEC-1 MUST create from a board linked as STEP a copy with outline, holes and component positions, and without nets or traces.
C5: A-UI-1 MUST ask for confirmation, saying that the copy no longer follows KiCad, and select the copy afterwards.
V1: A part of the copy can be moved, and a later save in KiCad changes only the linked board.
<!-- file: TC-1.md -->
---
id: TC-1
title: Copy and independence
verifies: [C1, C2, C4]
---

GoogleTest.
Given a linked two-layer board with 12 parts, 22 connections and 40 traces, when it is copied, then the copy has 12 parts, 22 connections and 40 traces, its part U3 can be moved, and one undo removes it.
When the KiCad file then moves U1, then the linked board's U1 has moved and the copy's has not.
Given a board linked as STEP with 3 components, then the copy has 3 parts and no nets.
<!-- file: TC-2.md -->
---
id: TC-2
title: Four layers
verifies: [C3]
---

GoogleTest.
Given a linked board with 4 copper layers, when a copy is asked for, then the result is `too_many_layers` with 4 and the project is unchanged.
<!-- file: TC-3.md -->
---
id: TC-3
title: Confirm
verifies: [C5]
---

Qt Test.
Given a linked board, when Make a copy is clicked and cancelled, then nothing is added; when it is confirmed, then "Controller board (copy)" is selected in the tree without the violet chip and Route is enabled.
<!-- file: prose.md -->
**Requirement.** Make a copy turns a linked KiCad board into an ordinary HackCAD board that can be edited. It brings the outline, holes, parts, nets, traces and vias. A short question first says that the copy no longer follows KiCad. The linked board stays in the project, and later changes in KiCad reach only that one.

A board with more than two copper layers cannot be copied, and the message says how many it has. A board linked as a STEP file has no connections in it, so its copy has only the outline, holes and parts.

**Rationale.** The link is read-only so that there is one master. A copy is the deliberate way out (SRC-19#p5). Two copper layers are the limit of HackCAD's board tool.

**Verification.** Core tests copy boards with two and four layers and reload the original.
