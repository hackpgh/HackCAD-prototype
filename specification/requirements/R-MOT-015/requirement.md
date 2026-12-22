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
pins: [specification@0.20.18]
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
