---
id: R-CAM-006
title: Recommended bit with a reason
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 6
source: [F-CAM-3.AC1, F-CAM-3.AC2, F-CAM-3.C3]
constrained_by: [A-CAM-1]
design: [SCR-CAM-02.E3, SCR-CAM-02.E4]
requires: [R-CAM-005]
hash: 1b9068bdf2cc
---

C1: A-CAM-1 MUST only recommend a tool whose type suits the operation, whose diameter is no larger than the narrowest place it must enter, and whose reach is at least the depth of the cut.
C2: A-CAM-1 MUST prefer tools owned by the space, and among those that qualify MUST take the largest diameter, then the tool already used in the job, then the lowest drawer name.
C3: A-CAM-1 MUST recommend an upcut tool for a pocket and a compression or downcut tool for an outline in sheet goods, if one qualifies.
C4: A-CAM-1 MUST recommend a 60 degree V-bit for engraved lines up to 0.6 mm wide if the space owns one.
C5: A-CAM-1 MUST give each recommendation a reason of one sentence that names the limit that decided it.
C6: A-CAM-1 MUST report "no suitable bit", with the size and type needed, when nothing qualifies.
C7: A-CAM-1 MUST NOT recommend an unsuitable tool instead.
V1: The T-track pocket gets the 1/4 in flat upcut from drawer B3, and the fence scale gets the 60 degree V-bit.
<!-- file: TC-1.md -->
---
id: TC-1
title: T-track pocket
verifies: [C1, C2, C3, C5]
---

**Runner.** GoogleTest (core)

**Given** owned bits: 1/4 in flat upcut (drawer B3, reach 25 mm), 1/8 in flat, 60 and 90 degree V-bits; a slot 3/4 in wide and 3/8 in deep with 1/8 in inside corners.

**When** a bit is recommended.

**Then** it is the 1/4 in flat upcut from B3, and the reason names the corner radius or the slot width.
<!-- file: TC-2.md -->
---
id: TC-2
title: Engraved scale
verifies: [C4]
---

**Runner.** GoogleTest (core)

**Given** the same bits and lines 0.02 in (0.508 mm) wide.

**When** a bit is recommended.

**Then** it is the 60 degree V-bit.
<!-- file: TC-3.md -->
---
id: TC-3
title: Too deep for every bit
verifies: [C1, C6, C7]
---

**Runner.** GoogleTest (core)

**Given** the same bits and a pocket 30 mm deep.

**When** a bit is recommended.

**Then** the result is "no suitable bit", asking for a flat bit of at most 1/4 in with a reach of at least 30 mm.
<!-- file: prose.md -->
**Requirement.** Each operation gets one recommended bit and one sentence that says why. The choice follows fixed rules, so the same job always gets the same answer.

- The toolpath engine must only recommend a tool whose type suits the operation, whose diameter is no larger than the narrowest place it must enter, and whose reach is at least the depth of the cut.
- The toolpath engine must prefer tools owned by the space, and among those that qualify must take the largest diameter, then the tool already used in the job, then the lowest drawer name.
- The toolpath engine must recommend an upcut tool for a pocket and a compression or downcut tool for an outline in sheet goods, if one qualifies.
- The toolpath engine must recommend a 60 degree V-bit for engraved lines up to 0.6 mm wide if the space owns one.
- The toolpath engine must give each recommendation a reason of one sentence that names the limit that decided it.
- The toolpath engine must report "no suitable bit", with the size and type needed, when nothing qualifies, and must not recommend an unsuitable tool instead.

**Rationale.** The rules come from the picker described in SRC-15#p54 and the two recommendations in SRC-20#p19 and SRC-20#p20. Largest-first is the usual choice for stiffness and speed. The 0.6 mm limit is assumed.

**Verification.** GoogleTest with a fixed set of the space's bits, including bits that are one step too wide or too short. The T-track pocket gets the 1/4 in flat upcut from drawer B3, and the fence scale gets the 60 degree V-bit.
