---
id: R-ELEC-038
title: Display picture area and Measure my display
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 38
source: [F-ELEC-7.C5, F-ELEC-7.AC5, F-ELEC-7.AC6, SRC-15#p28, SRC-19#p16]
requires: [R-ELEC-023]
constrained_by: [A-LIB-1, A-EVAL-1, A-UI-1]
design: [DLG-ELEC-08.E1, DLG-ELEC-08.E2, DLG-ELEC-08.E3, DLG-ELEC-08.E4, DLG-ELEC-08.S1, DLG-ELEC-08.S2, DLG-ELEC-08.I1, DLG-ELEC-08.I2, DLG-ELEC-08.I3, DLG-ELEC-08.A1]
hash: 681d94d4d90f
pins: [specification@0.21.4]
---

C1: A-LIB-1 MUST give every display part the width and height of its picture area and the offset of its centre from the module's centre.
C2: A-EVAL-1 MUST centre a window that is cut from a display on the picture area, with that area's size.
C3: A-UI-1 MUST offer Measure my display, which asks for module width, height and thickness, picture width and height, and the distances from the module's left and top edges to the picture, one at a time.
C4: A-LIB-1 MUST work out the offset as left distance + half the picture width − half the module width, and in the same way upwards from the top distance.
C5: A-UI-1 MUST refuse readings in which the picture is larger than the module or reaches beyond its edge, with the amount.
C6: A-LIB-1 MUST save the measured display in the member's library as a display part with the source "measured".
V1: A 121 × 76 mm module with a 108 × 65 mm picture, 8.6 mm from the left and 4.1 mm from the top, has an offset of 2.1 mm to the right and 1.4 mm up.
<!-- file: TC-1.md -->
---
id: TC-1
title: Offset and window (S6 step 13)
verifies: [C1, C2, C4]
---

GoogleTest.
Given the readings 121, 76, 108, 65, 8.6 and 4.1 mm, then the offset is +2.1 mm to the right and +1.4 mm up.
Given that display under a shell, when a window is cut from it, then the window is 108 × 65 mm and centred 2.1 mm right of and 1.4 mm above the module's centre.
Given every display in the built-in library, then its picture lies inside its module.
<!-- file: TC-2.md -->
---
id: TC-2
title: Measuring
verifies: [C3, C5, C6]
---

Qt Test.
Given Measure my display, when the seven readings are typed with Enter after each, then the result reads "The picture is 2.1 mm right of centre and 1.4 mm above it." and Save adds "My display" to the member's library with the source "measured".
When a picture width of 125 is typed for the 121 mm module, then it is refused; when the left distance is 16, then the message says that the picture is 3 mm past the right edge.
<!-- file: prose.md -->
**Requirement.** On many displays the picture is not in the middle of the module. Every display in the library knows the size of its picture and how far its centre is from the module's centre. A window cut for a display is centred on the picture.

For a display that is not listed, Measure my display asks for seven calliper readings, one at a time: module width, height and thickness, picture width and height, and the distance from the module's left and top edges to the picture. HackCAD works out the offset and saves the display in the member's own library. For a 121 × 76 mm module with a 108 × 65 mm picture that starts 8.6 mm from the left and 4.1 mm from the top, the picture is 2.1 mm right of centre and 1.4 mm above it. Readings that cannot be true are refused, with the amount.

**Rationale.** A window placed by the module's centre misses the picture, which was rated a high-severity problem (UF-57).

**Verification.** Core tests compute offsets and the window. A shell test measures a display from start to end.
