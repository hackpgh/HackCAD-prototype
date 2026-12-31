---
id: R-CAM-022
title: Workholding and grip check
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 22
source: [F-CAM-4.AC4, F-CAM-4.C5]
constrained_by: [A-CAM-2, A-CAM-1, A-KERN-1]
design: [DLG-CAM-01.E6, DLG-CAM-01.E7]
requires: [R-CAM-002, R-CAM-020]
hash: 6e7c221f7d49
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST let the member choose spoilboard and clamps, a vise with soft jaws, or tape, and place clamps or pick the gripped face.
C2: A-CAM-2 MUST work out the contact area between the jaws and the stock body itself, not its bounding box.
C3: A-CAM-2 MUST warn when the contact is less than 50% of the jaw's area, when the gripped wall is thinner than 6 mm, or when the gripped face is an as-cast surface that is not flat within 0.5 mm, naming the cause and the value.
C4: A-CAM-1 MUST require the member to confirm a grip warning for this setup before posting.
C5: A-CAM-1 MUST ask for the confirmation again when the stock, the face or the workholding changes.
C6: A-CAM-1 MUST ask for confirmation when no workholding has been chosen.
C7: A-CAM-1 MUST NOT treat missing workholding as a passed check.
V1: The side plate in soft jaws on its rib side passes, and a thin flange does not.
<!-- file: TC-1.md -->
---
id: TC-1
title: The rib side
verifies: [C1, C2]
---

**Runner.** GoogleTest (core)

**Given** the as-cast side plate, a vise with soft jaws of 100 x 25 mm, and the rib face picked.

**When** the grip is checked.

**Then** the contact is worked out from the body, is at least 50%, and "enough contact" is reported.
<!-- file: TC-2.md -->
---
id: TC-2
title: Three weak grips
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** a face with 30% contact, a flange 4 mm thick, and an as-cast face 0.8 mm out of flat.

**When** each is checked.

**Then** each is warned about with its own cause and the values 30%, 4 mm and 0.8 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Confirmation
verifies: [C4, C5, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** a job with a thin-face warning, and a job without workholding.

**When** posting is requested before and after confirming, and then the gripped face is changed.

**Then** both are refused before and allowed after confirming, and the change asks again.
<!-- file: prose.md -->
**Requirement.** A casting is not a block. The grip is checked on the shape that really sits in the vise, and the clamps are part of what the simulation avoids.

- The toolpath engine must let the member choose spoilboard and clamps, a vise with soft jaws, or tape, and place clamps or pick the gripped face.
- The simulation must work out the contact area between the jaws and the stock body itself, not its bounding box.
- The simulation must warn when the contact is less than 50% of the jaw's area, when the gripped wall is thinner than 6 mm, or when the gripped face is an as-cast surface that is not flat within 0.5 mm, naming the cause and the value.
- The toolpath engine must require the member to confirm a grip warning for this setup before posting, and must ask for the confirmation again when the stock, the face or the workholding changes.
- The toolpath engine must ask for confirmation when no workholding has been chosen, and must not treat missing workholding as a passed check.

**Rationale.** Soft jaws on a casting are a guess today (UF-43, SRC-22#p21). It is a warning and not a block, because HackCAD cannot measure clamping force. The three limits are assumed.

**Verification.** GoogleTest with the as-cast plate and modified copies. The side plate in soft jaws on its rib side passes, and a thin flange does not.
