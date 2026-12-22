---
id: R-FEAT-034
title: Add a lip and groove to halves that are already split
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 34
requires: [R-FEAT-022]
source: [F-FEAT-12.AC5, F-FEAT-12.C5]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1]
design: [SCR-MODEL-10.E9]
hash: d4d8349e742f
pins: [specification@0.20.9]
---

C1: A-EVAL-1 MUST add a lip to one picked body and a groove to another where their walls meet on a common plane, with the rules of R-FEAT-022.
C2: A-EVAL-1 MUST measure the wall along the seam and size the lip from the thinnest place.
C3: A-EVAL-1 MUST leave the lip out over openings that cross the seam.
C4: A-EVAL-1 MUST return an error when the bodies do not meet on one plane or no wall is closed along the seam.
V1: The result is compared with the two-part enclosure.
<!-- file: TC-1.md -->
---
id: TC-1
title: Same as the enclosure
verifies: [C1]
---

GoogleTest.

**Given** the solid of R-FEAT-022.TC-1, shelled and split by hand at Z 11.

**When** Lip is used with 0.2 mm, with the lip on the back half.

**Then** both bodies have the same volume as those of the enclosure (± 0.01 mm³).
<!-- file: TC-2.md -->
---
id: TC-2
title: Uneven wall and port
verifies: [C2, C3]
---

GoogleTest.

**Given** halves with walls of 2 and 3 mm and a 10 mm wide port across the seam.

**When** Lip is used.

**Then** the lip is 0.9 mm thick everywhere and is interrupted over the port.
<!-- file: TC-3.md -->
---
id: TC-3
title: Refused
verifies: [C4]
---

GoogleTest.

**Given** two bodies 1 mm apart; two solid blocks on one plane.

**When** Lip is used on each pair.

**Then** the codes are no_common_plane and no_wall_on_seam.
<!-- file: prose.md -->
**Requirement.** Two bodies that meet on a plane get a lip and a matching groove afterwards. The shape follows the same rules as in the two-part enclosure: the lip is on the inner side of the wall, with the printer's gap. If the wall is uneven, the thinnest place decides. Where an opening such as a USB port crosses the seam, the lip stops on both sides of it. Bodies that do not meet on one plane are refused.

**Rationale.** Cases are often split first and refined later, also when they come from another tool (SRC-18#p33).

**Verification.** Comparison with the enclosure and a case with a port.
