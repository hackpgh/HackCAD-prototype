---
id: R-CAM-007
title: Feeds and speeds presets within the machine's limits
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 7
source: [F-CAM-3.AC4, F-CAM-3.C4]
constrained_by: [A-CAM-1, A-PROF-1]
design: [SCR-CAM-02.E5]
requires: [R-CAM-005, R-CAM-004]
hash: e8765f5ef539
pins: [specification@0.21.3]
---

C1: A-CAM-1 MUST work out the feed as spindle speed x flutes x chip load, with the chip load from the tool's entry for the material, multiplied by 0.7 for Gentle, 1.0 for Normal and 1.25 for Fast.
C2: A-CAM-1 MUST default to Normal.
C3: A-CAM-1 MUST limit the spindle speed to the machine's range first and then work out the feed from the limited speed.
C4: A-CAM-1 MUST limit the feed to the machine's maximum.
C5: A-CAM-1 MUST report that the value was limited.
C6: A-CAM-1 MUST set the plunge feed to 30% of the feed, and no higher than the machine's maximum Z feed.
C7: A-CAM-1 MUST NOT supply a feed when the tool has no chip load for the material.
C8: A-CAM-1 MUST ask for the missing chip load.
C9: A-CAM-1 MUST refuse an edited feed, plunge or spindle speed that is not a finite number greater than zero or that is above the machine's limit.
C10: A-CAM-1 MUST keep the last valid value.
C11: A-UI-1 MUST show the spindle speed, feed, plunge and chip load beside the preset, with their units.
V1: The three presets give three feeds in the ratio 0.7 : 1 : 1.25 until a machine limit is reached.
<!-- file: TC-1.md -->
---
id: TC-1
title: Worked example
verifies: [C1, C2, C6]
---

**Runner.** GoogleTest (core)

**Given** 18000 rpm, 2 flutes, chip load 0.05 mm, and a machine allowing 5000 mm/min in X/Y, 1000 in Z and 10000 to 30000 rpm.

**When** each preset is chosen.

**Then** the feeds are 1260, 1800 and 2250 mm/min, and the plunge feeds are 378, 540 and 675 mm/min.
<!-- file: TC-2.md -->
---
id: TC-2
title: Machine limits
verifies: [C3, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** the same bit on a machine with at most 10000 rpm, and then on one with at most 2000 mm/min at 18000 rpm.

**When** Normal is chosen on the first and Fast on the second.

**Then** the first gives 10000 rpm and 1000 mm/min; the second gives 2000 mm/min marked as limited.
<!-- file: TC-3.md -->
---
id: TC-3
title: Nothing is made up
verifies: [C7, C8, C9, C10]
---

**Runner.** GoogleTest (core)

**Given** a bit with no chip load for brass, and a job with a feed of 1800 mm/min.

**When** brass is chosen, and the feed is edited to 0, -5, NaN and 99999 in turn.

**Then** the operation asks for a chip load and has no feed; every edit is refused and 1800 is kept.
<!-- file: TC-4.md -->
---
id: TC-4
title: The numbers stay visible
verifies: [C11]
---

**Runner.** Qt Test (shell)

**Given** the operation panel with Normal chosen.

**When** Gentle is chosen.

**Then** the four numbers are visible with units before and after, and the feed changes from 1800 to 1260 mm/min.
<!-- file: prose.md -->
**Requirement.** Feeds follow from the bit, the material and the machine. Gentle, Normal and Fast change how hard the bit works. The numbers are always visible, can be edited, and never go past what the machine allows.

- The toolpath engine must work out the feed as spindle speed x flutes x chip load, with the chip load from the tool's entry for the material, multiplied by 0.7 for Gentle, 1.0 for Normal and 1.25 for Fast, and must default to Normal.
- The toolpath engine must limit the spindle speed to the machine's range first and then work out the feed from the limited speed.
- The toolpath engine must limit the feed to the machine's maximum, and must report that the value was limited.
- The toolpath engine must set the plunge feed to 30% of the feed, and no higher than the machine's maximum Z feed.
- The toolpath engine must not supply a feed when the tool has no chip load for the material, and must ask for the missing chip load.
- The toolpath engine must refuse an edited feed, plunge or spindle speed that is not a finite number greater than zero or that is above the machine's limit, and must keep the last valid value.
- The app window must show the spindle speed, feed, plunge and chip load beside the preset, with their units.

**Rationale.** Plain words lead and the numbers stay on screen (UF-32, SRC-16#p32). The speed is limited before the feed so that a slow spindle does not push too much material past each flute. **Assumed:** the factors 0.7, 1.0 and 1.25 and the 30% plunge.

**Verification.** GoogleTest with worked numbers; Qt Test for what is shown. The three presets give three feeds in the ratio 0.7 : 1 : 1.25 until a machine limit is reached.
