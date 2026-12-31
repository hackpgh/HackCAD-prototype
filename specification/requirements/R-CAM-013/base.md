---
id: R-CAM-013
title: Hole operations from the hole's type
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 13
source: [F-CAM-2.AC3, F-CAM-2.AC4, F-CAM-2.C3]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E1, SCR-CAM-02.E2, SCR-CAM-06.I2]
requires: [R-CAM-009]
hash: c399a1388459
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST create these sequences: plain hole, spot and drill; tapped hole, spot, tap drill and tap; countersunk hole, drill and countersink; counterbored hole, drill and counterbore pocket; hole with a fit, drill undersize and helical bore.
C2: A-CAM-1 MUST group holes of the same type and size into one operation per step.
C3: A-CAM-1 MUST withdraw the drill to 2 mm above the stock after every peck of at most three diameters when the hole is deeper than three diameters.
C4: A-CAM-1 MUST aim a fitted bore at the middle of its limits and finish with a spring pass of 0.1 mm.
C5: A-CAM-1 MUST tap at a feed equal to the pitch x spindle speed.
C6: A-CAM-1 MUST refuse to tap on a machine whose profile does not declare tapping support.
C7: A-CAM-1 MUST refuse a drill whose diameter differs from the hole by more than 0.05 mm unless the member accepts it.
C8: A-CAM-1 MUST state the difference in size.
C9: A-CAM-1 MUST cut a hole with a flat bit along a helix when no drill of its size is owned and the flat bit is smaller than the hole.
V1: The side plate's hole group turns into spot, drill and Tap M5, and its bore measures within Ø22 H7.
<!-- file: TC-1.md -->
---
id: TC-1
title: M5 group
verifies: [C1, C2]
---

**Runner.** GoogleTest (core)

**Given** six M5 tapped holes, 12 mm deep, on a machine that can tap.

**When** operations are made.

**Then** three operations result, spot, drill 4.2 mm and Tap M5, each with six positions.
<!-- file: TC-2.md -->
---
id: TC-2
title: Bearing bore
verifies: [C4]
---

**Runner.** GoogleTest (core)

**Given** a hole of Ø22 H7 (22.000 to 22.021 mm).

**When** the bore is made and simulated.

**Then** the finished diameter is 22.0105 mm within 0.005, and the last pass removes 0.1 mm.
<!-- file: TC-3.md -->
---
id: TC-3
title: Deep hole
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** a 3 mm drill and a hole 20 mm deep.

**When** the path is made.

**Then** no peck is deeper than 9 mm, and the drill rises to 2 mm above the stock between pecks.
<!-- file: TC-4.md -->
---
id: TC-4
title: No tapping support
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** the M5 holes on the shipped Shapeoko profile.

**When** operations are made.

**Then** spot and drill are made, and the tap step is refused with "tap these by hand" in its note and on the setup sheet.
<!-- file: TC-5.md -->
---
id: TC-5
title: Tap feed
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** M5 x 0.8 at 300 rpm on a machine that can tap.

**When** the operation is read.

**Then** the feed is 240 mm/min, and editing it separately is refused.
<!-- file: TC-6.md -->
---
id: TC-6
title: Wrong drill
verifies: [C7, C8, C9]
---

**Runner.** GoogleTest (core)

**Given** a 6.0 mm hole, with an owned 6.35 mm drill and a 3.175 mm flat bit.

**When** the operation is made.

**Then** the drill is refused with a difference of 0.35 mm, and a helical cut with the flat bit is offered.
<!-- file: prose.md -->
**Requirement.** A hole carries its thread, fit or countersink. Those decide which operations it gets, and their sizes come from the model.

- The toolpath engine must create these sequences: plain hole, spot and drill; tapped hole, spot, tap drill and tap; countersunk hole, drill and countersink; counterbored hole, drill and counterbore pocket; hole with a fit, drill undersize and helical bore.
- The toolpath engine must group holes of the same type and size into one operation per step.
- The toolpath engine must withdraw the drill to 2 mm above the stock after every peck of at most three diameters when the hole is deeper than three diameters.
- The toolpath engine must aim a fitted bore at the middle of its limits and finish with a spring pass of 0.1 mm.
- The toolpath engine must tap at a feed equal to the pitch x spindle speed, and must refuse to tap on a machine whose profile does not declare tapping support.
- The toolpath engine must refuse a drill whose diameter differs from the hole by more than 0.05 mm unless the member accepts it, and must state the difference in size.
- The toolpath engine must cut a hole with a flat bit along a helix when no drill of its size is owned and the flat bit is smaller than the hole.

**Rationale.** "You choose tools and passes; the sizes come from the model" (SRC-22#p15). Tapping with the wrong feed, or on a spindle that cannot keep time, breaks the tap in the work. **Assumed:** the peck depth, the 2 mm withdrawal, the 0.05 mm tolerance, and tapping support as a profile field that is off in both shipped profiles.

**Verification.** GoogleTest with the side plate's holes and with machines that cannot tap. The side plate's hole group turns into spot, drill and Tap M5, and its bore measures within Ø22 H7.
