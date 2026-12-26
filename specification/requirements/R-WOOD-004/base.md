---
id: R-WOOD-004
title: Grain direction and the space's saw
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 4
source: [F-WOOD-2.C2, F-WOOD-2.C3, F-WOOD-2.AC2, F-WOOD-2.AC5]
constrained_by: [A-UI-1, A-PROF-1, A-DOC-1, M-STOCK-1]
design: [SCR-WOOD-02.E2, SCR-WOOD-02.E3, SCR-WOOD-02.E5, SCR-WOOD-02.S3, SCR-WOOD-02.A1, UXR-WOOD-001]
requires: [R-WOOD-003]
hash: 646cde4aaf38
pins: [specification@0.20.9]
---

C1: A-UI-1 MUST draw an arrow along the grain on the rectangle while it is drawn, and on the selected part afterwards.
C2: A-UI-1 MUST name the two grain choices by the current side lengths, as "along the 20 in side", and by "length" and "width" when both sides are equal.
C3: A-DOC-1 MUST store the grain as one of the part's own directions, so that it turns with the part; the default is the sheet's or board's grain where the part was drawn.
C4: A-PROF-1 MUST provide a saw profile with a kerf and a keep-grain setting, shipped as "Table saw" with 1/8 in and keep grain on, which a space can change.
C5: A-UI-1 MUST fill kerf and grain handling from the saw profile and explain each in one line on hover.
C6: A-UI-1 MUST say "MDF has no grain" for a stock without grain, and still store a direction when the member picks one.
V1: Names follow the size, the direction turns with the part, and the saw's values are filled in.
<!-- file: TC-1.md -->
---
id: TC-1
title: Names follow the size
verifies: [C1, C2, C6]
---

Qt Test.

**Given** plywood on the sheet,
**when** the rectangle is 20 × 14, then 14 × 14, and then the stock is MDF,
**then** the choices read "along the 20 in side" and "along the 14 in side"; "length" and "width"; and "MDF has no grain"; the arrow is visible before the part is committed.
<!-- file: TC-2.md -->
---
id: TC-2
title: Grain turns with the part
verifies: [C3]
---

GoogleTest.

**Given** a part with its grain along its 20 in side, lying along X,
**when** the part is turned 90° about Z,
**then** its grain still runs along the 20 in side, now along Y.
<!-- file: TC-3.md -->
---
id: TC-3
title: The space's saw
verifies: [C4, C5]
---

Qt Test.

**Given** the shipped saw profile, and a space profile with a kerf of 3/32 in,
**when** each is active and the panel opens,
**then** the field reads 1/8 in, then 3/32 in, and hovering it shows one line of explanation.
<!-- file: prose.md -->
**Requirement.** An arrow on the part shows which way the grain runs, from the moment the rectangle is drawn. The two choices are named by the part's own sides, for example "along the 20 in side" and "along the 14 in side"; for a square they are called length and width. The direction belongs to the part and turns with it. It starts as the sheet's own grain. For a material without grain the panel says so. The width of the saw's cut (kerf) and whether to keep the grain direction come from the space's saw profile. It ships as "Table saw" with 1/8 in and grain kept; each setting has a one-line explanation.

**Rationale.** "Along width" was ambiguous before the part existed (SRC-20#p27, UF-29). The 1/8 in kerf is from SRC-23#p18.

**Verification.** Qt Test for names and arrow; GoogleTest for storage.
