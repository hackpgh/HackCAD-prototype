---
id: R-MOT-003
title: Gear pair from a ratio and a tooth size
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 3
source: [F-MOT-1.AC1, F-MOT-1.AC4, F-MOT-1.C3]
constrained_by: [A-MOT-1, A-PROF-1]
design: [DLG-MOTION-01.E1, DLG-MOTION-01.E2, DLG-MOTION-01.E3, DLG-MOTION-01.E4, DLG-MOTION-01.E5, DLG-MOTION-01.E6, DLG-MOTION-01.E7, DLG-MOTION-01.S1, DLG-MOTION-01.S2, DLG-MOTION-01.I2, UXR-MOTION-001.C2]
requires: [R-MOT-001]
hash: d31de822ef8b
pins: [specification@0.21.4]
---

C1: A-MOT-1 MUST use module 0.8 for Fine, 1.0 for Medium and 1.5 for Coarse, with a pressure angle of 20 degrees.
C2: A-MOT-1 MUST take the backlash from the printer profile's running clearance.
C3: A-MOT-1 MUST, when the distance is free, use the smallest pinion of 20 teeth or more that gives a whole number of teeth for the large gear.
C4: A-MOT-1 MUST set the distance between centres to module x (teeth 1 + teeth 2) / 2.
C5: A-MOT-1 MUST, when the distance is fixed by two shafts, use the tooth counts that meet both the distance and the ratio, and otherwise offer the two nearest ratios at this tooth size and every other tooth size that fits, without changing anything by itself.
C6: A-MOT-1 MUST refuse a gear with fewer than 12 teeth, and a ratio that is not between 1 : 1 and 10 : 1 for one pair.
C7: A-MOT-1 MUST let module, pressure angle (14.5 to 25 degrees), backlash and tooth counts be changed under More.
C8: A-MOT-1 MUST keep both gears at the same module and pressure angle.
C9: A-UI-1 MUST keep the distance between centres fixed while the pinion is dragged around the large gear.
V1: 3 : 1 at Medium gives 20 and 60 teeth, 40 mm apart.
<!-- file: TC-1.md -->
---
id: TC-1
title: Free distance
verifies: [C1, C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** Medium and the ratios 3 : 1, 2.5 : 1 and 7 : 3.

**When** pairs are made.

**Then** they have 20 and 60, 20 and 50, and 21 and 49 teeth, at 40, 35 and 35 mm.
<!-- file: TC-2.md -->
---
id: TC-2
title: Fixed distance
verifies: [C5]
---

**Runner.** GoogleTest (core)

**Given** shafts 40 mm apart at Medium.

**When** 3 : 1 and then 2.5 : 1 are asked for.

**Then** the first gives 20 and 60; the second gives no gears and offers 23 and 57 (2.48 : 1) and 22 and 58 (2.64 : 1).
<!-- file: TC-3.md -->
---
id: TC-3
title: Limits
verifies: [C6, C7, C8]
---

**Runner.** GoogleTest (core)

**Given** the panel.

**When** a pinion of 11 teeth, ratios of 0 and 12 : 1, and a pressure angle of 40 degrees are entered.

**Then** each is refused with the allowed range, and the last valid pair is kept.
<!-- file: TC-4.md -->
---
id: TC-4
title: Dragging the pinion
verifies: [C9]
---

**Runner.** Qt Test (shell)

**Given** the 20 and 60 tooth pair on the carriage.

**When** the pinion is dragged round by 70 degrees.

**Then** the distance stays 40.000 mm, and the teeth stay in mesh.
<!-- file: prose.md -->
**Requirement.** The member gives a ratio and Fine, Medium or Coarse. HackCAD finds whole tooth counts that mesh, and always offers a way on when the wish does not fit.

- The motion engine must use module 0.8 for Fine, 1.0 for Medium and 1.5 for Coarse, with a pressure angle of 20 degrees, and must take the backlash from the printer profile's running clearance.
- The motion engine must, when the distance is free, use the smallest pinion of 20 teeth or more that gives a whole number of teeth for the large gear.
- The motion engine must set the distance between centres to module x (teeth 1 + teeth 2) / 2.
- The motion engine must, when the distance is fixed by two shafts, use the tooth counts that meet both the distance and the ratio, and otherwise offer the two nearest ratios at this tooth size and every other tooth size that fits, without changing anything by itself.
- The motion engine must refuse a gear with fewer than 12 teeth, and a ratio that is not between 1 : 1 and 10 : 1 for one pair.
- The motion engine must let module, pressure angle (14.5 to 25 degrees), backlash and tooth counts be changed under More, and must keep both gears at the same module and pressure angle.
- The app window must keep the distance between centres fixed while the pinion is dragged around the large gear.

**Rationale.** Ratio first, engineering terms later (UF-12). The 12 teeth are the printable minimum in SRC-27#p14. **Assumed:** the modules for Fine and Coarse, the 20-tooth start, and the largest ratio.

**Verification.** GoogleTest with a table of ratios and distances. 3 : 1 at Medium gives 20 and 60 teeth, 40 mm apart.
