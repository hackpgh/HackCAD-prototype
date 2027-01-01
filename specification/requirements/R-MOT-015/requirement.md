---
id: R-MOT-015
title: Moving weight against the spring range
status: active
version: pending
rev: 1
page: REQ.MOT
slot: reqs
order: 15
source: [F-MOT-4.AC1, F-MOT-4.AC2, F-MOT-4.AC3, F-MOT-4.AC4, F-MOT-4.C1, F-MOT-4.C2, F-MOT-4.C3]
constrained_by: [A-MOT-1, A-LIB-1]
design: [DLG-MOTION-06.E1, DLG-MOTION-06.E2, DLG-MOTION-06.E3, DLG-MOTION-06.E4, DLG-MOTION-06.E5, DLG-MOTION-06.E6, DLG-MOTION-06.E7, DLG-MOTION-06.S1, DLG-MOTION-06.S2, DLG-MOTION-06.S3, DLG-MOTION-06.S4, DLG-MOTION-06.S5, DLG-MOTION-06.S6, DLG-MOTION-06.I1, DLG-MOTION-06.I2, DLG-MOTION-06.A1, SCR-ASM-01.E3]
requires: [R-ASM-004]
hash: 2b364b449d8b
pins: [specification@0.21.4]
refs: [A-MOT-1]
---

C1: A-MOT-1 MUST work out the moving weight as volume x density over the moving part and everything fixed to it, without reference bodies, within 1%; where a material has a range of densities, as the lowest and the highest weight.
C2: A-MOT-1 MUST show green when the weight is within the range including its ends, amber when it is below the range but at least half of its lower end, and red when it is above the range or less than half of its lower end.
C9: A-MOT-1 MUST give a result and a colour only when all of the lifted weight is known, no bought part among it is only shown as a reference, every weight that it may have gives the same result, each mechanism is held by the frame, and nothing that is lifted rests on something else.
C10: A-MOT-1 MUST compare the weight with the range only when as many mechanisms lift the part as the range is stated for or a whole multiple of that, and MUST otherwise say, without a colour, how many are used and for how many the range is stated.
C11: A-MOT-1 MUST say which parts were counted with their weight and material, which references were left out, that the weight is calculated, and that what will stand on the part is not counted.
C12: A-MOT-1 MUST show no colour and no weight while the parts are being rebuilt, after a rebuild that failed, and until the weight of the last rebuild is worked out.
C3: A-MOT-1 MUST state the effect: below the range, "would rise a little on its own"; far below, "would spring up by itself"; above, "may fall when you let go".
C4: A-MOT-1 MUST suggest, when the result is not green, the library mechanism of the same kind whose range includes the weight and has its middle nearest to it, or say which range to look for when there is none; a mechanism whose figures are made up as an example MUST be called one.
C5: A-MOT-1 MUST update the result within 200 ms of a rebuild while the dialog is open.
C6: A-MOT-1 MUST warn in the Joints list for every mechanism in use whose result is not green, also after the dialog was closed.
C7: A-MOT-1 MUST report "weight unknown", without a colour, when any moving part has no material or no density, and name that part.
C8: A-MOT-1 MUST replace the mechanism by the suggestion with one click, keeping its joints where the mounting pattern is the same, and otherwise leaving the new one in the old place without joints and asking to place and join it.
C13: A-MOT-1 MUST take a weight that the member typed for a part in place of the calculated one, until the shape of that part changes.
V1: 10.2 lb on a 14 to 22 lb mechanism shows amber and suggests the light-duty mechanism.
