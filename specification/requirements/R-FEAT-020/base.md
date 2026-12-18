---
id: R-FEAT-020
title: Make an idler end from a mirrored motor mount
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 20
requires: [R-FEAT-019, R-FEAT-016]
source: [F-FEAT-6.AC4]
constrained_by: [A-EVAL-1, A-LIB-1, A-UI-1, M-FEAT-1, A-DOC-1]
design: [SCR-MODEL-11.E11, SCR-MODEL-11.S5]
hash: b17a6517a612
pins: [specification@0.12.6]
---

C1: A-EVAL-1 MUST replace, in the copy only, the motor's bore and mounting holes by one slot for the idler's bolt, centred on the motor shaft and parallel to the belt.
C2: A-EVAL-1 MUST make the slot 10 mm long between its centres by default and as wide as the clearance hole of the idler's bolt, M5 by default.
C3: A-DOC-1 MUST store this as its own step after the mirror, so that the copy still follows every other change of the original.
C4: A-UI-1 MUST offer the action only on a mirrored copy that contains the holes of a motor footprint, and say why when it is grey.
V1: The original and the copy are compared before and after.
<!-- file: TC-1.md -->
---
id: TC-1
title: Only the copy changes
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** an end plate with a NEMA 17 footprint (Ø22 bore, four M3 holes on a 31 mm square), mirrored about the rail, belt along X.

**When** the copy is made an idler end; then the original becomes 1 mm thicker.

**Then** the copy has one slot 5.5 mm wide, with centres 10 mm apart along X, and no motor holes; the original still has five holes; both are 1 mm thicker.
<!-- file: TC-2.md -->
---
id: TC-2
title: Where it is offered
verifies: [C4]
---

Qt Test.

**Given** the mirrored motor end and a mirrored plain box.

**When** the menu of each is opened.

**Then** it is enabled on the first, and grey with "Works on a copy of a motor mount" on the second.
<!-- file: prose.md -->
**Requirement.** "Make this an idler end" is offered on a mirrored copy of a motor mount. It fills the motor's bore and screw holes in the copy and cuts a slot for the idler's bolt, centred where the shaft was and in the direction of the belt, so that the belt can be tightened. The slot is 10 mm long and fits an M5 bolt (the bolt size and the measure between centres are assumed). It is a separate step: the original is untouched, and the copy still follows its other changes. If there is no motor mount, the action is grey with "Works on a copy of a motor mount".

**Rationale.** Keeping Mirror plain and naming the second action makes both predictable (SRC-27#p9).

**Verification.** Both ends are measured.
