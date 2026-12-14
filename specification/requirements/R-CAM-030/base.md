---
id: R-CAM-030
title: Air-cut test and corrections
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 30
source: [F-CAM-6.AC1, F-CAM-6.AC2, F-CAM-6.AC3, F-CAM-6.C2, F-CAM-6.C3]
constrained_by: [A-CAM-3, A-PROF-1]
design: [DLG-CAM-04.E8, DLG-CAM-04.E9, DLG-CAM-04.S2, DLG-CAM-04.S3]
requires: [R-CAM-029, R-CAM-024]
hash: 569692b6e89e
---

C1: A-CAM-3 MUST write a test with a 50 mm square, a 50 mm circle and a 10 mm Z movement, with every point at least 10 mm above zero, no spindle start, no bit change, and a feed of at most 500 mm/min or the machine's maximum if that is lower.
C2: A-CAM-3 MUST refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X and Y, 25 mm in Z).
C3: A-CAM-3 MUST be able to write the test for a profile whose only missing parts are the bit-change block and the air-cut confirmation, because the test uses neither.
C4: A-PROF-1 MUST reverse an axis that the member reports as moving the wrong way.
C5: A-PROF-1 MUST correct an axis's scale by intended size / measured size when the difference is 5% or less.
C6: A-PROF-1 MUST refuse to correct a larger difference, sending the member back to the units.
C7: A-PROF-1 MUST record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, and the circle was round, all in the same test and after the last correction.
C8: A-PROF-1 MUST require a new test after any change to travel, units, axis directions, scales or the start block.
V1: A machine with X reversed passes on the second test, and its circle still runs in the right direction.
<!-- file: TC-1.md -->
---
id: TC-1
title: A harmless file
verifies: [C1]
---

**Runner.** GoogleTest (core)

**Given** a profile with 300 x 180 x 45 mm travel and 1000 mm/min.

**When** the test is written.

**Then** the interpreter finds the square, the circle and the Z movement, the lowest Z is 10 mm, the highest feed is 500 mm/min, and there is no M3, M4 or bit change.
<!-- file: TC-2.md -->
---
id: TC-2
title: When it is refused
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** profiles without travel Z, without units, with 40 mm of X travel, and one that lacks only the bit-change block.

**When** the test is requested for each.

**Then** the first three are refused with the reason; the fourth is written, and posting a job to it is still refused.
<!-- file: TC-3.md -->
---
id: TC-3
title: X runs backwards
verifies: [C4, C7, C8]
---

**Runner.** GoogleTest (core)

**Given** a test whose report says X moved the wrong way and everything else was right.

**When** the report is entered, and a second test is written.

**Then** X is reversed, the confirmation is still outstanding, the second file has X negated and G2 and G3 swapped, and a good second report confirms the profile.
<!-- file: TC-4.md -->
---
id: TC-4
title: Scale or units
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** squares that measure 49.0, 1.97, and 1270 mm instead of 50.

**When** each is entered.

**Then** 49.0 gives a scale of 1.0204 and a new test; the other two leave the scale at 1 and send the member to the units.
<!-- file: TC-5.md -->
---
id: TC-5
title: Changes ask for a new test
verifies: [C8]
---

**Runner.** GoogleTest (core)

**Given** a Ready profile.

**When** its Y direction, and then its start block, is changed.

**Then** it is Not ready each time, with the air-cut test named.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: The Genmitsu in air
verifies: [C1, C4]
---

**Runner.** manual, on the machine

**Given** the Genmitsu with its measured travel, no bit fitted, and a second person at the emergency stop.

**When** the test is saved and run.

**Then** the machine draws a square and a circle 10 mm or more above the bed with the spindle off, and the wizard's questions can be answered from what was seen.
<!-- file: prose.md -->
**Requirement.** A short file that cannot cut shows whether the machine moves the right way, the right distance, and in round circles. What the member saw corrects the profile. The test has to be passed again after every correction.

- The G-code post must write a test with a 50 mm square, a 50 mm circle and a 10 mm Z movement, with every point at least 10 mm above zero, no spindle start, no bit change, and a feed of at most 500 mm/min or the machine's maximum if that is lower.
- The G-code post must refuse to write the test while any travel, feed or unit is missing, or when the travel is too small for it (60 mm in X and Y, 25 mm in Z).
- The G-code post must be able to write the test for a profile whose only missing parts are the bit-change block and the air-cut confirmation, because the test uses neither.
- The profile store must reverse an axis that the member reports as moving the wrong way.
- The profile store must correct an axis's scale by intended size / measured size when the difference is 5% or less, and must refuse to correct a larger difference, sending the member back to the units.
- The profile store must record the air cut as confirmed only when every axis moved the right way, both sides measure 50 mm within 0.5 mm, and the circle was round, all in the same test and after the last correction.
- The profile store must require a new test after any change to travel, units, axis directions, scales or the start block.

**Rationale.** The test and its corrections come from UC-19 (SRC-15#p56, SRC-16#p27). Scaling away a large error would hide a mistake in the units, which is a factor of 25.4. The 5%, the 0.5 mm and the feed limit are assumed. The test may run before the bit-change commands are known, so that the Genmitsu's travel and directions can be proved early; it still cannot be posted to.

**Verification.** GoogleTest checks the text with the separate interpreter and applies corrections. The manual test runs on the Genmitsu. A machine with X reversed passes on the second test, and its circle still runs in the right direction.
