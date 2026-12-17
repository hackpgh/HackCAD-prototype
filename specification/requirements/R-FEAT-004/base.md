---
id: R-FEAT-004
title: Offer to take the matching regions too
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 4
requires: [R-FEAT-002]
source: [F-FEAT-1.AC2]
constrained_by: [A-KERN-1, A-UI-1, A-SOLV-1, A-DOC-1]
design: [SCR-MODEL-05.S5]
hash: 555eb9afdbab
pins: [specification@0.10.28]
---

C1: A-KERN-1 MUST find the regions of the same sketch that have the same shape as the picked one, also turned or mirrored, within 0.001 mm.
C2: A-UI-1 MUST show "Select the matching one too?" for one match and "Select all 4 matching regions?" (with the count) for more, with Yes and No.
C3: A-UI-1 MUST ask once per picked region and close the question when the member picks another region, drags or types.
C4: A-DOC-1 MUST store the accepted regions as separate references, so that they stay selected when their shapes become different later.
V1: Two mirrored slots are offered; a slightly longer one is not.
<!-- file: TC-1.md -->
---
id: TC-1
title: What counts as matching
verifies: [C1]
---

GoogleTest.

**Given** a sketch with an L-shaped region, its mirror image, the same turned by 90°, and one that is 0.01 mm longer.

**When** the matches of the first are requested.

**Then** exactly the second and the third are returned.
<!-- file: TC-2.md -->
---
id: TC-2
title: Router table slots
verifies: [C2, C3, C4]
---

Qt Test.

**Given** the router table sketch with two 3/4 in slots.

**When** one slot is clicked, E pressed, Yes clicked, −3/8 in typed and Enter pressed; later one slot is made 1 in wide.

**Then** the card reads "Select the matching one too?"; both slots are 3/8 in deep in one step; after the change both are still cut. A second run without an answer, typing at once, closes the card and cuts one slot.
<!-- file: prose.md -->
**Requirement.** When a region is picked for an extrude and the same sketch has others of exactly the same shape (also turned or mirrored, within 0.001 mm), a small card asks "Select the matching one too?", or names the number if there are more. Yes adds them all, No or simply going on leaves them out. The question comes once per pick. The added regions are remembered one by one, so they stay part of the step even if one is changed later.

**Rationale.** In the router table, both T-track slots need the same cut, and members forgot the second one (SRC-15#p25, SRC-20#p9).

**Verification.** A sketch with equal, mirrored and nearly equal regions.
