---
id: R-CAM-014
title: Countersink, engrave and V-carve
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 14
source: [F-CAM-2.C2, F-CAM-3.AC2]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E2, SCR-CAM-02.E8]
requires: [R-CAM-009]
hash: 46ca82e360d0
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST set a countersink's depth so that its diameter at the surface matches the hole's countersink diameter within 0.05 mm, for the angle of the bit that is used.
C2: A-CAM-1 MUST engrave a line along its centre at the depth that gives the line's width, taking the bit's angle and tip width into account.
C3: A-CAM-1 MUST V-carve closed shapes by varying the depth so that the bit touches both edges.
C4: A-CAM-1 MUST NOT cut outside the shape by more than 0.02 mm.
C5: A-CAM-1 MUST limit every V-cut to the bit's cutting length and to the stock's thickness less 1 mm.
C6: A-CAM-1 MUST flatten the floor at that depth.
C7: A-CAM-1 MUST report where a floor was flattened.
C8: A-CAM-1 MUST report lines narrower than the bit's tip as "will be wider than drawn", with both widths.
V1: A 60 degree bit engraves the fence scale's 0.02 in lines at 0.44 mm deep.
<!-- file: TC-1.md -->
---
id: TC-1
title: Fence scale
verifies: [C2]
---

**Runner.** GoogleTest (core)

**Given** lines 0.508 mm wide and a 60 degree bit with a sharp tip.

**When** the path is made.

**Then** the depth is 0.440 mm within 0.005 over every line.
<!-- file: TC-2.md -->
---
id: TC-2
title: Two angles
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** a countersink 9.8 mm across at the surface over a 4.8 mm hole.

**When** it is cut with a 90 and with an 82 degree bit.

**Then** both measure 9.8 mm within 0.05 at the surface, and the tip depths are 4.90 and 5.64 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: A wide letter
verifies: [C3, C4, C5, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a letter with a 40 mm wide stroke in 12 mm stock and a 60 degree bit with a 15 mm cutting length.

**When** it is V-carved.

**Then** no cut is deeper than 11 mm, the floor is flat there, the place is reported, and nothing is cut outside the edge by more than 0.02 mm.
<!-- file: TC-4.md -->
---
id: TC-4
title: Too fine for the tip
verifies: [C8]
---

**Runner.** GoogleTest (core)

**Given** a line 0.1 mm wide and a bit with a 0.2 mm tip.

**When** the path is made.

**Then** it is reported as 0.2 mm instead of 0.1 mm.
<!-- file: prose.md -->
**Requirement.** Pointed bits cut wider as they go deeper, so the depth is worked out from the width that the model asks for.

- The toolpath engine must set a countersink's depth so that its diameter at the surface matches the hole's countersink diameter within 0.05 mm, for the angle of the bit that is used.
- The toolpath engine must engrave a line along its centre at the depth that gives the line's width, taking the bit's angle and tip width into account.
- The toolpath engine must V-carve closed shapes by varying the depth so that the bit touches both edges, and must not cut outside the shape by more than 0.02 mm.
- The toolpath engine must limit every V-cut to the bit's cutting length and to the stock's thickness less 1 mm, must flatten the floor at that depth, and must report where a floor was flattened.
- The toolpath engine must report lines narrower than the bit's tip as "will be wider than drawn", with both widths.

**Rationale.** Fine lines need a pointed bit; a flat one would leave blunt grooves (SRC-20#p20). Without a depth limit, a wide letter could be cut straight through the board.

**Verification.** GoogleTest with trigonometric reference values. A 60 degree bit engraves the fence scale's 0.02 in lines at 0.44 mm deep.
