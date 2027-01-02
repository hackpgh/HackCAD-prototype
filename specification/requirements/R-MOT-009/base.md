---
id: R-MOT-009
title: Collisions and tight clearances during motion
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 9
source: [F-MOT-2.AC1, F-MOT-2.AC4, F-MOT-2.C5]
constrained_by: [A-MOT-1, A-ASM-1]
design: [SCR-MOTION-01.E5, SCR-MOTION-01.E6, SCR-MOTION-01.S2, SCR-MOTION-01.S3, SCR-MOTION-01.I2]
requires: [R-MOT-008, R-ASM-009]
hash: 769b7ef82086
pins: [specification@0.21.4]
---

C1: A-MOT-1 MUST check for collisions at least every 0.1 s of the study and at least every 2 mm of movement of any part.
C2: A-MOT-1 MUST narrow the first contact down to 0.1 mm or 0.1 degrees.
C3: A-MOT-1 MUST stop playback at the first contact and report both parts, the time and the joint values.
C4: A-MOT-1 MUST include reference bodies unless the member turns them off.
C5: A-MOT-1 MUST leave out pairs that a joint or an intended fit holds in contact.
C6: A-MOT-1 MUST report each pair of parts that are not joined and come closer than 20 mm at the end of a joint's travel, or closer than 1 mm at any time, with the distance and the moment.
C7: A-MOT-1 MUST check all of the study's time even after the first contact when the member asks for the complete list.
C8: A-MOT-1 MUST report "not checked", and not "no collisions", when the check was cancelled or failed, or for a part that could not be checked.
V1: The slider reports no collisions, and the camera 12 mm from the idler end at full travel.
<!-- file: TC-1.md -->
---
id: TC-1
title: The camera at full travel
verifies: [C3, C4, C5, C6]
---

**Runner.** GoogleTest (core)

**Given** the slider with a camera envelope that is 12 mm from the idler end plate at 500 mm.

**When** the full travel is run with reference bodies on and off.

**Then** there are no collisions, the 12 mm at 500 mm is reported, and with them off it is not.
<!-- file: TC-2.md -->
---
id: TC-2
title: First contact
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a block moving at 50 mm/s towards a post 123.4 mm away.

**When** the study is run.

**Then** it stops at 123.4 mm within 0.1, at 2.47 s within 0.01, and names both parts.
<!-- file: TC-3.md -->
---
id: TC-3
title: A thin part at speed
verifies: [C1, C2]
---

**Runner.** GoogleTest (core)

**Given** a block 5 mm long at 500 mm/s crossing a sheet 0.5 mm thick.

**When** the study is run.

**Then** the contact is found.
<!-- file: TC-4.md -->
---
id: TC-4
title: Complete or not at all
verifies: [C7, C8]
---

**Runner.** GoogleTest (core)

**Given** a study with three contacts, and one that is cancelled half way.

**When** the complete list is asked for.

**Then** the first lists three, and the second reads "not checked".
<!-- file: prose.md -->
**Requirement.** While a study runs, parts are checked against each other, and against reference bodies such as a camera. A hit stops the playback, and a near miss is reported.

- The motion engine must check for collisions at least every 0.1 s of the study and at least every 2 mm of movement of any part, and must narrow the first contact down to 0.1 mm or 0.1 degrees.
- The motion engine must stop playback at the first contact and report both parts, the time and the joint values.
- The motion engine must include reference bodies unless the member turns them off, and must leave out pairs that a joint or an intended fit holds in contact.
- The motion engine must report each pair of parts that are not joined and come closer than 20 mm at the end of a joint's travel, or closer than 1 mm at any time, with the distance and the moment.
- The motion engine must check all of the study's time even after the first contact when the member asks for the complete list.
- The motion engine must report "not checked", and not "no collisions", when the check was cancelled or failed, or for a part that could not be checked.

**Rationale.** The check every 0.1 s is from SRC-27#p22. On its own it could step over a thin part at high speed, so a limit on distance is added. The 20 mm, which makes the 12 mm of the tutorial a warning, the 1 mm and the 2 mm are assumed.

**Verification.** GoogleTest with parts placed to collide, to pass by, and to be thin. The slider reports no collisions, and the camera 12 mm from the idler end at full travel.
