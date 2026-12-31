---
id: R-PRT-008
title: Plate packing by quantity
status: active
version: 0.2.0
rev: 0
page: REQ.PRT
slot: reqs
order: 8
source: [F-PRT-3.C4, F-PRT-3.C5, F-PRT-3.AC3, F-PRT-3.AC4]
constrained_by: [A-PRT-1, A-DOC-1, M-PRT-1]
design: [SCR-PRINT-01.E4, SCR-PRINT-01.E5, SCR-PRINT-01.S4, SCR-PRINT-01.I4, SCR-PRINT-01.I5]
requires: [R-PRT-003, R-PRT-004, R-PRT-006]
hash: ba72dca014f3
pins: [specification@0.21.4]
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
C10: A-DOC-1 MUST store the plates, mark them out of date when a packed body changes, and treat packing as one undoable step.
C11: A-PRT-1 MUST pack 100 bodies within 5 s.
V1: No two bodies are closer than 5 mm, materials never mix, the Gridfinity set needs at most three plates, and repeating gives the same result.
<!-- file: TC-1.md -->
---
id: TC-1
title: The Gridfinity set on the MK4
verifies: [C1, C5, C6, C9]
---

GoogleTest.

**Given** a 126 × 84 baseplate and the variants 41.5 × 41.5 (quantity 2), 83.5 × 41.5 (2), 125.5 × 41.5 (1) and 125.5 × 83.5 (1), all PLA in one slot,
**when** packed for the Prusa MK4,
**then** seven bodies lie on at most three plates, every footprint is inside 5…245 × 5…205 mm, and every pair is at least 5 mm apart.
<!-- file: TC-2.md -->
---
id: TC-2
title: Materials and colours stay apart
verifies: [C3, C4]
---

GoogleTest.

**Given** six 50 mm boxes, three PETG and three PLA, two of the PLA ones white and one black,
**when** packed for the P1S + AMS, then for the MK4,
**then** the first gives two plates (PETG, PLA) and the second three (PETG, white PLA, black PLA).
<!-- file: TC-3.md -->
---
id: TC-3
title: Same input, same plates; too big is listed
verifies: [C2, C7, C8]
---

GoogleTest.

**Given** a 250 × 210 × 5 plate, a 300 × 20 × 5 bar and ten 30 mm cubes on the MK4,
**when** packed twice,
**then** both results are identical, the plate is alone on its bed, and the bar is on no plate and is listed with "X over by 50".
<!-- file: TC-4.md -->
---
id: TC-4
title: Out of date and undo
verifies: [C10]
---

Qt Test.

**Given** packed plates,
**when** a packed body is made longer, then undone twice,
**then** the plates are dimmed with "The model changed · Pack again" after the change, valid after the first undo, and gone after the second.
<!-- file: TC-5.md -->
---
id: TC-5
title: A hundred bodies
verifies: [C11]
---

GoogleTest benchmark.

**Given** 100 boxes with sides between 10 and 80 mm from a fixed seed,
**when** packed for the MK4,
**then** it finishes within 5 s on the CI reference machine and passes the distance checks of TC-1.
<!-- file: prose.md -->
**Requirement.** Pack places every copy of every printed body on as many plates as needed. Bodies stay 5 mm apart and 5 mm from the edge of the bed; a body that only fits without that edge may use it. Larger bodies go first, and a new plate starts only when a body fits none of the plates already begun. Bodies are turned about the vertical but never tipped: they keep the chosen side down, or the recommended one if none was chosen. Plates are kept to one material; on a printer with one slot, also to one colour. With variants, the quantities of the variant table are used. A body that is too big is left off and listed with the reason. Packing the same parts twice gives the same plates. If a part changes later, the plates are shown as out of date until packed again. A hundred bodies take at most 5 seconds.

**Rationale.** Packing by quantity is in SRC-25#p16, grouping by material in SRC-27#p23. SRC-25 shows three plates for its set of seven bodies; a tighter packing may need fewer, so the rule is "at most three". Distances and the time limit are assumed.

**Verification.** GoogleTest with sets of boxes; the checks measure the plates and do not depend on a particular layout.
