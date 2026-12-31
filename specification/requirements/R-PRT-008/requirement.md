---
id: R-PRT-008
title: Plate packing by quantity
status: active
version: pending
rev: 1
page: REQ.PRT
slot: reqs
order: 8
source: [F-PRT-3.C4, F-PRT-3.C5, F-PRT-3.AC3, F-PRT-3.AC4]
constrained_by: [A-PRT-1, A-DOC-1, M-PRT-1]
design: [SCR-PRINT-01.E4, SCR-PRINT-01.E5, SCR-PRINT-01.S4, SCR-PRINT-01.I4, SCR-PRINT-01.I5]
requires: [R-PRT-003, R-PRT-004, R-PRT-006]
hash: 422dd70c9799
pins: [specification@0.21.4]
refs: [A-DOC-1, A-PRT-1]
---

C1: A-PRT-1 MUST place every copy of every printed body, in its quantity, on plates of the chosen printer, with at least 5 mm between bodies and 5 mm to the edge of the bed.
C2: A-PRT-1 MUST reduce the edge distance to what remains, down to 0, for a body that fits the bed only without it.
C3: A-PRT-1 MUST NOT put bodies whose slots hold different materials on one plate, except a single body that itself uses several slots.
C4: A-PRT-1 MUST NOT put bodies of different colours on one plate when the printer has one slot.
C5: A-PRT-1 MUST orient a body without a chosen orientation in its recommended one, and turn bodies only about the vertical while packing.
C6: A-PRT-1 MUST start a new plate only when a body fits no started plate of its group, and place larger bodies first.
C7: A-PRT-1 MUST give the same plates for the same input.
C8: A-PRT-1 MUST leave a body that fails the bed check off the plates and list it with its reason.
C9: A-PRT-1 MUST take the quantities of the variant table, one body set per variant, when packing variants.
C10: A-DOC-1 MUST store the plates, mark them out of date when a packed body or its quantity changes, also by a placing in Assembly, and treat packing as one undoable step.
C11: A-PRT-1 MUST pack 100 bodies within 5 s.
V1: No two bodies are closer than 5 mm, materials never mix, the Gridfinity set needs at most three plates, and repeating gives the same result.
