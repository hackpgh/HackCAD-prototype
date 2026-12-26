---
id: R-LIB-006
title: Cut a part's footprint into its host
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 6
requires: [R-LIB-005, R-FEAT-016]
source: [F-LIB-2.AC1, F-LIB-2.AC2, F-LIB-2.AC3, F-LIB-2.AC7]
constrained_by: [A-LIB-1, A-EVAL-1, A-KERN-1, A-NAME-1, A-PRM-1, M-LIB-1, A-UI-1]
design: [SCR-LIB-02.E7, SCR-LIB-02.S3, SCR-LIB-02.I4]
hash: 9676a8a4333b
pins: [specification@0.20.18]
---

C1: A-EVAL-1 MUST cut the footprint into the host as one step, "Footprint · <part>", at the part's place, when the part is joined.
C2: A-LIB-1 MUST leave out holes that the host already has at the same place with the same or a larger size, and cut the missing ones.
C3: A-EVAL-1 MUST move, resize and remove the cut with the part.
C4: A-EVAL-1 MUST size the cuts by the fits that the footprint names, using the printer's or machine's gaps.
C5: A-LIB-1 MUST ship T-track whose footprint is a slot of the track's own width and depth, with the slot's centre line as a connector and its screws' pilot holes.
C6: A-UI-1 MUST cut into the touched body only, and let the member tick others.
C7: A-EVAL-1 MUST report the cuts that meet no material, and keep the part.
V1: Motor, T-track and magnet footprints are cut and moved.
<!-- file: TC-1.md -->
---
id: TC-1
title: Only the missing holes
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** an 80 × 80 × 6 mm plate with a Ø22.5 bore in the middle.

**When** a NEMA 17 is joined to the bore; then moved by 10 mm; then deleted.

**Then** four screw holes are added and no second bore; after the move, bore from the footprint and holes are at the new place and the old bore stays; after deleting only the first bore is left. The history had one step "Footprint · NEMA 17".
<!-- file: TC-2.md -->
---
id: TC-2
title: T-track
verifies: [C5]
---

GoogleTest.

**Given** a 24 × 20 × 3/4 in table top.

**When** a 24 in T-track is inserted 4 in from the front edge to its centre line.

**Then** the slot has the track's width and depth plus its fit, its centre lies 4.000 in from the edge, and the track's top is level with the table (± 0.1 mm).
<!-- file: TC-3.md -->
---
id: TC-3
title: Magnet and misses
verifies: [C4, C6, C7]
---

GoogleTest.

**Given** a foot with a flat bottom and a second body below it; printer.press = 0.05.

**When** a 6 × 2 mm magnet is joined to the bottom of the foot; then moved so that it lies half outside and then fully outside.

**Then** the pocket is Ø5.95 × 2 mm and only in the foot; half outside the cut is made where there is material; outside one cut is reported as missing the part.
<!-- file: prose.md -->
**Requirement.** When a part inserted as Footprint is joined, its holes, pockets or slots are cut into the body it sits on. They form one step in that body's history, named after the part. Holes that are already there in the right size are not cut again. If the part is moved, changed to another size or deleted, the cut follows. The gaps come from the fits named in the footprint and the member's printer or machine. Only the touched body is cut unless others are ticked. Cuts that miss the material are reported ("Two holes miss the part") and the part stays.

T-track is part of the library from this stage: its footprint is a slot as wide and deep as the track. Dimensions go to the centre line of the slot, which is how woodworkers measure it.

**Rationale.** One action replaces drawing a bore and four holes, and moving a motor no longer means moving five things (SRC-15#p25, SRC-20#p7, SRC-23#p10).

**Verification.** Cuts for a motor, a T-track and a magnet.
