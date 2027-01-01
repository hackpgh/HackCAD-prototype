---
id: R-SKT-045
title: One interface sketch shapes both sides of a join
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 45
source: [F-SKT-11.C4, F-SKT-11.AC5]
constrained_by: [A-ASM-1, A-DOC-1, A-EVAL-1, A-UI-1]
requires: [R-SKT-011]
design: [SCR-SKETCH-08]
hash: 94d05708eca9
pins: [specification@0.21.4]
---

C1: A-ASM-1 MUST own the interface sketch, on the plane where the joint's two parts meet, and delete it together with the joint.
C2: A-EVAL-1 MUST add the shape, extruded by the depth, to the one part, and cut the same shape from the other.
C3: A-EVAL-1 MUST enlarge the cut by the fit clearance on each side of the outline, and by the same clearance in depth.
C4: A-UI-1 MUST let the clearance be picked as Clearance, Running, Slip or Press, with the number from the printer or machine profile, or typed as a value per side.
C5: A-EVAL-1 MUST rebuild both parts when the sketch, the depth or the fit changes.
C6: A-DOC-1 MUST swap the part that adds and the part that cuts on request.
C7: A-DOC-1 MUST show the result in each part's history as a step named after the joint, which can be suppressed there.
C8: A-UI-1 MUST show a red ghost with the reason, and not apply the shape, when a side cannot be built.
C9: A-UI-1 MUST keep OK disabled until the sketch holds at least one region.
V1: A dovetail is drawn once; both parts' volumes and the gap between them are measured, before and after a change.
<!-- file: TC-1.md -->
---
id: TC-1
title: A dovetail with 0.2 mm
verifies: [C1, C2, C3]
---

Framework: GoogleTest.

**Given** two 60 × 40 × 20 blocks that meet on a plane with a fastened joint; a trapezoid drawn on that plane, 10 wide at the base, 16 at the top and 8 high; a depth of 5 and a clearance of 0.2 per side.

**When** the interface is built with the first block adding it.

**Then** the first block's volume grows by 104 × 5 = 520 mm³ within 0.1; the second block's recess is the trapezoid offset outwards by 0.2 and 5.2 deep; the distance between the two bodies' flanks is 0.2 within 1e-3.
<!-- file: TC-2.md -->
---
id: TC-2
title: One change, two parts
verifies: [C5, C6]
---

Framework: GoogleTest.

**Given** the built dovetail.

**When** the top width becomes 18; then the parts are swapped.

**Then** both bodies change at the first step and the gap is still 0.2; after the second, the second block carries the dovetail and the first the slot.
<!-- file: TC-3.md -->
---
id: TC-3
title: The named fits
verifies: [C4]
---

Framework: Qt Test.

**Given** a printer profile with printer.slip = 0.2 and printer.press = 0.

**When** Slip and then Press are chosen, and then 0.35 is typed.

**Then** the number beside the fit reads 0.2, 0 and 0.35 per side, and the cut follows each.
<!-- file: TC-4.md -->
---
id: TC-4
title: In the history, and with the joint
verifies: [C1, C7]
---

Framework: GoogleTest.

**Given** the dovetail between the parts Front and Back on the joint "Corner".

**When** the step "Corner interface" is suppressed in Back; it is restored; the joint is deleted.

**Then** Back has no slot while it is suppressed; after the deletion neither part has the shape, and the sketch is gone.
<!-- file: TC-5.md -->
---
id: TC-5
title: It does not fit
verifies: [C8, C9]
---

Framework: Qt Test.

**Given** a lid 2 mm thick and an interface with a depth of 3.

**When** the panel is open with nothing drawn; a circle is drawn; OK is tried.

**Then** OK is disabled at first; then the ghost is red with "The cut goes through Lid, which is only 2 mm thick", and neither part changes.
<!-- file: prose.md -->
**Requirement.** For a join between two parts (a dovetail, a peg and socket, a lid's lip), select the joint and choose Interface sketch. The sketch lies on the plane where the parts meet and belongs to the joint. Draw the shape once and say which part adds it; the other has it cut. The two can be swapped.

The cut is larger than the shape by the fit clearance on every side, and deeper by the same amount (the extra depth is assumed). The fit is picked as Clearance, Running, Slip or Press, with the number from the printer or machine profile, or typed. Change the shape, the depth or the fit, and both parts follow. Each part's history shows the join as a step of its own.

If one side cannot be built, for example because the cut would break through, the preview is red with the reason and nothing is applied.

**Rationale.** UF-90 is a Must. The parts match because there is only one shape; two sketches with equal numbers would drift apart at the first change. Fits use the same profile values as every other fit.

**Verification.** A dovetail is drawn once; both parts' volumes and the gap between them are measured, before and after a change.

- TC-1 (GoogleTest): A dovetail with 0.2 mm.
- TC-2 (GoogleTest): One change, two parts.
- TC-3 (Qt Test): The named fits.
- TC-4 (GoogleTest): In the history, and with the joint.
- TC-5 (Qt Test): It does not fit.
