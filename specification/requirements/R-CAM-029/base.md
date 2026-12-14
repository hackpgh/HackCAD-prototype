---
id: R-CAM-029
title: Guided setup of an unknown machine
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 29
source: [F-CAM-6.AC1, F-CAM-6.AC4, F-CAM-6.C1, F-CAM-6.C4]
constrained_by: [A-UI-1, A-PROF-1]
design: [DLG-CAM-04.E1, DLG-CAM-04.E2, DLG-CAM-04.E3, DLG-CAM-04.E4, DLG-CAM-04.E5, DLG-CAM-04.E7, DLG-CAM-04.E10, DLG-CAM-04.E11, DLG-CAM-04.S1, DLG-CAM-04.I1, DLG-CAM-04.I2]
requires: [R-CAM-004, R-CAM-026]
hash: 24a31a678c4f
---

C1: A-UI-1 MUST ask in this order for a starting template or a machine to copy, travel in X, Y and Z, units and maximum feeds, the spindle's range and who starts the spindle, the way bits are changed and Z is measured again, and probe support.
C2: A-UI-1 MUST show empty fields for values that are not known.
C3: A-UI-1 MUST NOT suggest a travel.
C4: A-UI-1 MUST NOT copy travel or an air-cut confirmation from another machine.
C5: A-PROF-1 MUST refuse a travel outside 10 to 5000 mm or a feed outside 1 to 50000 mm/min.
C6: A-PROF-1 MUST show the value in the other unit to expose a mistake between inches and mm.
C7: A-UI-1 MUST open an incomplete profile at its first missing value.
C8: A-UI-1 MUST keep what was entered when the wizard is closed.
C9: A-PROF-1 MUST save a profile to the space library only when it is Ready, with the member's name and the date.
C10: A-PROF-1 MUST let a profile that is Not ready be kept in the member's own library.
C11: A-PROF-1 MUST keep the earlier version when a shared profile is replaced.
C12: A-PROF-1 MUST show who changed what.
V1: The Genmitsu's profile becomes Ready only after its travel, feeds, spindle and bit-change commands are supplied and the air-cut test is confirmed.
<!-- file: TC-1.md -->
---
id: TC-1
title: Finish the Genmitsu
verifies: [C1, C2, C3, C4, C7, C8]
---

**Runner.** Qt Test (shell)

**Given** the shipped Genmitsu profile.

**When** Finish setup is clicked, travel X is typed, and the wizard is closed and opened again.

**Then** it opens at travel X with an empty field, and later at travel Y with X kept.
<!-- file: TC-2.md -->
---
id: TC-2
title: Copying a machine
verifies: [C2, C3, C4]
---

**Runner.** Qt Test (shell)

**Given** New machine is started as a copy of the Shapeoko.

**When** the travel step is reached.

**Then** all three travels are empty, and the air-cut test is outstanding.
<!-- file: TC-3.md -->
---
id: TC-3
title: Unlikely values
verifies: [C5, C6]
---

**Runner.** GoogleTest (core)

**Given** a new profile.

**When** travel X of 0, 5, 9999 and -300 mm and a feed of 0 are entered, and then 11.8 with inches chosen.

**Then** the first five are refused with the range, and the last is stored as 299.72 mm and shown in both units.
<!-- file: TC-4.md -->
---
id: TC-4
title: Sharing
verifies: [C9, C10, C11, C12]
---

**Runner.** GoogleTest (core)

**Given** a Not ready profile, a Ready one, and a second version of the Ready one with more travel.

**When** each is saved to the space library.

**Then** the first is refused with what is missing; the others are offered to a second member, the first version is kept, and the change of travel is listed with name and date.
<!-- file: prose.md -->
**Requirement.** A wizard asks for what HackCAD must know about a machine and explains how to measure it. Nothing is filled in with a guess. The Genmitsu starts here, at its missing travel.

- The app window must ask in this order for a starting template or a machine to copy, travel in X, Y and Z, units and maximum feeds, the spindle's range and who starts the spindle, the way bits are changed and Z is measured again, and probe support.
- The app window must show empty fields for values that are not known, must not suggest a travel, and must not copy travel or an air-cut confirmation from another machine.
- The profile store must refuse a travel outside 10 to 5000 mm or a feed outside 1 to 50000 mm/min, and must show the value in the other unit to expose a mistake between inches and mm.
- The app window must open an incomplete profile at its first missing value, and must keep what was entered when the wizard is closed.
- The profile store must save a profile to the space library only when it is Ready, with the member's name and the date, and must let a profile that is Not ready be kept in the member's own library.
- The profile store must keep the earlier version when a shared profile is replaced, and must show who changed what.

**Rationale.** The source copies a known machine as a base (SRC-16#p27). Travel is left out of the copy, because a wrong travel is worse than none. The accepted ranges are assumed.

**Verification.** Qt Test walks through the wizard; GoogleTest covers limits and saving. The Genmitsu's profile becomes Ready only after its travel, feeds, spindle and bit-change commands are supplied and the air-cut test is confirmed.
