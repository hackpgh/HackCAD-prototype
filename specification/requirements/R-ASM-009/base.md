---
id: R-ASM-009
title: Interference and tightest gap
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 9
source: [F-ASM-3.AC1, F-ASM-3.AC2, F-ASM-3.C2]
constrained_by: [A-ASM-1, A-KERN-1]
design: [SCR-ASM-02.E3, SCR-ASM-02.E4, SCR-ASM-02.E5, SCR-ASM-02.E6, SCR-ASM-02.E7, SCR-ASM-02.S2, SCR-ASM-02.S3, SCR-ASM-02.S4]
requires: [R-ASM-005]
hash: f4fb5b1f274c
pins: [specification@0.21.4]
---

C1: A-ASM-1 MUST report each pair of bodies whose shared volume is more than 0.001 mm3, with both names and the volume.
C2: A-ASM-1 MUST NOT report parts that only touch.
C3: A-ASM-1 MUST list an overlap that comes from a fit stored on a feature apart as intended, as long as it is no deeper than that fit.
C4: A-ASM-1 MUST report the smallest distance between bodies that do not touch, with both names.
C5: A-ASM-1 MUST include reference bodies, such as travel envelopes, unless the member turns them off.
C6: A-ASM-1 MUST be able to check the positions as shown, with all sliding joints at their highest limit, and with all at their lowest.
C7: A-ASM-1 MUST mark the result out of date when a part, a joint value or a fit changes.
C8: A-ASM-1 MUST report a body that could not be checked instead of leaving it out.
C9: A-ASM-1 MUST check the handheld's nine bodies in under 2 s, and 500 parts in under 30 s in the background, on the minimum hardware.
V1: The handheld gives 9 bodies, 0 overlaps and a tightest gap of 0.2 mm.
<!-- file: TC-1.md -->
---
id: TC-1
title: Overlap, touch, gap
verifies: [C1, C2, C4]
---

**Runner.** GoogleTest (core)

**Given** two 20 mm cubes that overlap by 1 mm, two that share a face, and two 0.2 mm apart.

**When** each pair is checked.

**Then** the first gives 400 mm3 within 0.1, the second nothing, and the third a gap of 0.200 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Press fit
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** a 22 mm bearing in a bore of 21.95 mm with fit_press, and the same bearing in a bore of 21.5 mm with that fit.

**When** each is checked.

**Then** the first is listed as intended; the second is an overlap.
<!-- file: TC-3.md -->
---
id: TC-3
title: Drawers and envelope
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** three drawers on sliders up to 22 in, a travel envelope, and a pod 1.4 in from it.

**When** the check is run as shown and with all open, with reference bodies on and off.

**Then** no overlaps are reported, the 1.4 in gap is found only with them on, and a post placed in a drawer's path is reported only when all are open.
<!-- file: TC-4.md -->
---
id: TC-4
title: Never silently incomplete
verifies: [C7, C8]
---

**Runner.** GoogleTest (core)

**Given** a body with broken geometry among five.

**When** the check is run, and then a part is moved.

**Then** the result reads 4 checked and 1 not checked with its name, and then "out of date".
<!-- file: TC-5.md -->
---
id: TC-5
title: Budget
verifies: [C9]
---

**Runner.** GoogleTest (core)

**Given** the handheld, and the 500-part assembly, on the CI reference machine.

**When** each is checked.

**Then** they take under 2 s and under 30 s, and the app stays usable during the second.
<!-- file: prose.md -->
**Requirement.** Every pair of bodies is compared. Overlaps are listed with their size, overlaps that a press fit intends are listed apart, and the tightest gap is given.

- The assembly solver must report each pair of bodies whose shared volume is more than 0.001 mm3, with both names and the volume, and must not report parts that only touch.
- The assembly solver must list an overlap that comes from a fit stored on a feature apart as intended, as long as it is no deeper than that fit.
- The assembly solver must report the smallest distance between bodies that do not touch, with both names.
- The assembly solver must include reference bodies, such as travel envelopes, unless the member turns them off.
- The assembly solver must be able to check the positions as shown, with all sliding joints at their highest limit, and with all at their lowest.
- The assembly solver must mark the result out of date when a part, a joint value or a fit changes, and must report a body that could not be checked instead of leaving it out.
- The assembly solver must check the handheld's nine bodies in under 2 s, and 500 parts in under 30 s in the background, on the minimum hardware.

**Rationale.** Fits by design are listed apart (SRC-18#p28). Open drawers and the mill's envelope are checked in SRC-23#p16. A silent omission would look like a pass. The volume limit and the times are assumed.

**Verification.** GoogleTest with exact solids; the tutorials' values as acceptance tests. The handheld gives 9 bodies, 0 overlaps and a tightest gap of 0.2 mm.
