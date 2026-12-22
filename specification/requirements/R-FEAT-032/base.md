---
id: R-FEAT-032
title: Print a zigzag spring in place
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 32
requires: [R-FEAT-009]
source: [F-FEAT-12.AC1, F-FEAT-12.C3, F-FEAT-12.C6]
constrained_by: [A-EVAL-1, A-KERN-1, A-PROF-1, A-UI-1]
design: [SCR-MODEL-15.E3, SCR-MODEL-15.S3]
hash: ec3375f8aaf6
pins: [specification@0.20.9]
---

C1: A-EVAL-1 MUST connect a moving and a fixed body by a zigzag strip with the given number of turns, along the direction of travel.
C2: A-EVAL-1 MUST make the free length so that the turns do not touch after the full travel: travel + 2 × turns × strip thickness + (2 × turns − 1) × clearance at least.
C3: A-EVAL-1 MUST keep the clearance, printer.hinge by default, between the spring and everything it does not join, and between the moving and the fixed body.
C4: A-EVAL-1 MUST return one connected body, so that lever, spring and wall print in one piece.
C5: A-EVAL-1 MUST return an error when there is no room for the free length, and name the missing length.
C6: A-UI-1 MUST show the spring in its released and compressed position.
V1: The toaster's lever spring is made and its gaps are measured.
<!-- file: TC-1.md -->
---
id: TC-1
title: Lever spring
verifies: [C1, C2, C3, C4]
---

GoogleTest.

**Given** the toaster's liner and lever, 4 turns, travel 30 mm, clearance 0.4 mm, strip 0.8 mm, enough room.

**When** the spring is made.

**Then** the result is one closed body; the free length is at least 39.2 mm; the spring has 4 turns; the smallest distance to the walls is 0.4 mm (± 0.01).
<!-- file: TC-2.md -->
---
id: TC-2
title: No room
verifies: [C5]
---

GoogleTest.

**Given** the same with 27.2 mm of room.

**When** the spring is made.

**Then** it is refused with 12 mm missing.
<!-- file: TC-3.md -->
---
id: TC-3
title: Preview
verifies: [C6]
---

Qt Test.

**Given** the spring of TC-1 in the open panel.

**When** the preview switch is set to compressed.

**Then** the lever is drawn 30 mm further and no two turns overlap.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Printed lever
verifies: [C3, C4]
---

Manual check on the space's printer.

**Given** the sliced toaster liner with lever and spring in PETG, 0.4 mm nozzle.

**When** it is printed and the lever pressed 20 times.

**Then** the lever moves freely after the first press, travels 30 mm (± 1) and comes back up each time.
<!-- file: prose.md -->
**Requirement.** The member picks the part that moves and the part that stays, the number of turns and the travel. HackCAD builds a thin zigzag between them that is long enough not to close up at full travel, with the print-in-place gap (0.4 mm by default) to everything it does not touch. Lever, spring and wall become one body that prints in one go. The strip is two nozzle widths thick and the spring 10 mm wide by default (assumed). The preview shows it released and compressed. If there is not enough room, the missing length is named: "The spring needs 12 mm more room for this travel".

**Rationale.** No metal spring has to be bought or fitted (SRC-24#p9). How strongly it pushes depends on filament and print settings and is not calculated; the Test fit and a printed sample answer that.

**Verification.** Geometry checks on the released and the compressed spring, and one print.
