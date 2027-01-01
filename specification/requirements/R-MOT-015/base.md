---
id: R-MOT-015
title: Moving weight against the spring range
status: active
version: 0.2.0
rev: 0
page: REQ.MOT
slot: reqs
order: 15
source: [F-MOT-4.AC1, F-MOT-4.AC2, F-MOT-4.AC3, F-MOT-4.AC4, F-MOT-4.C1, F-MOT-4.C2, F-MOT-4.C3]
constrained_by: [A-MOT-1, A-LIB-1]
design: [DLG-MOTION-06.E1, DLG-MOTION-06.E2, DLG-MOTION-06.E3, DLG-MOTION-06.E4, DLG-MOTION-06.S1, DLG-MOTION-06.S2, DLG-MOTION-06.S3, DLG-MOTION-06.S4, DLG-MOTION-06.A1]
requires: [R-ASM-004]
hash: 6e5447913370
pins: [specification@0.21.4]
---

C1: A-MOT-1 MUST work out the moving weight as volume x density over the moving part and everything fixed to it, without reference bodies, within 1%.
C2: A-MOT-1 MUST show green when the weight is within the range including its ends, amber when it is below the range but at least half of its lower end, and red when it is above the range or less than half of its lower end.
C3: A-MOT-1 MUST state the effect: below the range, "would rise a little on its own"; far below, "would spring up by itself"; above, "may fall when you let go".
C4: A-MOT-1 MUST suggest, when the result is not green, the library mechanism of the same kind whose range includes the weight and has its middle nearest to it, or say which range to look for when there is none.
C5: A-MOT-1 MUST update the result within 200 ms of a rebuild while the dialog is open.
C6: A-MOT-1 MUST warn in the Joints list when a mechanism in use stops being green after the dialog was closed.
C7: A-MOT-1 MUST report "weight unknown", without a colour, when any moving part has no material or no density, and name that part.
C8: A-MOT-1 MUST replace the mechanism by the suggestion with one click, keeping its joints where the mounting pattern is the same, and otherwise asking for its place.
V1: 10.2 lb on a 14 to 22 lb mechanism shows amber and suggests the light-duty model.
<!-- file: TC-1.md -->
---
id: TC-1
title: The coffee table
verifies: [C2, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** a panel of 10.2 lb, a mechanism for 14 to 22 lb, and a light-duty one in the library for 8 to 14 lb.

**When** the check is made.

**Then** it is amber, "would rise a little on its own", and the light-duty one is suggested.
<!-- file: TC-2.md -->
---
id: TC-2
title: At the limits
verifies: [C2, C3]
---

**Runner.** GoogleTest (core)

**Given** weights of 6.9, 7.0, 13.9, 14.0, 22.0 and 22.1 lb on 14 to 22 lb.

**When** each is checked.

**Then** they are red "would spring up", amber, amber, green, green, and red "may fall when you let go".
<!-- file: TC-3.md -->
---
id: TC-3
title: What counts
verifies: [C1, C7]
---

**Runner.** GoogleTest (core)

**Given** a 500 x 300 x 19 mm panel with a density of 700 kg/m3, a 1 kg handle fixed to it, and a reference body; then the handle without a material.

**When** the weight is worked out.

**Then** it is 2.995 kg within 1%, and then "weight unknown: Handle".
<!-- file: TC-4.md -->
---
id: TC-4
title: Live, and replaced
verifies: [C5, C6, C8]
---

**Runner.** Qt Test (shell)

**Given** the dialog open with the panel of TC-1.

**When** the panel is made thicker until it weighs 14 lb, set back, and the suggestion is clicked.

**Then** the result turns green without reopening, returns to amber, and the light-duty mechanism takes the place with its joints kept.
<!-- file: TC-5.md -->
---
id: TC-5
title: Nothing suitable
verifies: [C4]
---

**Runner.** GoogleTest (core)

**Given** a 40 lb panel, and no mechanism above 22 lb.

**When** the check is made.

**Then** it is red, nothing is suggested, and the text says to look for a range that includes 40 lb.
<!-- file: prose.md -->
**Requirement.** The weight of everything that moves with the mechanism is compared with the range that its maker states, and the result is said in words.

- The motion engine must work out the moving weight as volume x density over the moving part and everything fixed to it, without reference bodies, within 1%.
- The motion engine must show green when the weight is within the range including its ends, amber when it is below the range but at least half of its lower end, and red when it is above the range or less than half of its lower end.
- The motion engine must state the effect: below the range, "would rise a little on its own"; far below, "would spring up by itself"; above, "may fall when you let go".
- The motion engine must suggest, when the result is not green, the library mechanism of the same kind whose range includes the weight and has its middle nearest to it, or say which range to look for when there is none.
- The motion engine must update the result within 200 ms of a rebuild while the dialog is open, and must warn in the Joints list when a mechanism in use stops being green after the dialog was closed.
- The motion engine must report "weight unknown", without a colour, when any moving part has no material or no density, and name that part.
- The motion engine must replace the mechanism by the suggestion with one click, keeping its joints where the mounting pattern is the same, and otherwise asking for its place.

**Rationale.** UF-47 asks for the live check, and SRC-26#p13 gives the numbers and wording. **Assumed:** the limits of amber and red; a panel that is too heavy is red because it can fall on someone. A weight worked out without one part's material would look right and be wrong.

**Verification.** GoogleTest with weights at and around each limit; Qt Test for the wording. 10.2 lb on a 14 to 22 lb mechanism shows amber and suggests the light-duty model.
