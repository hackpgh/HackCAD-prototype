---
id: UC-MOTION-01
title: Make a matched gear pair
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
persona: [all]
serves: [F-MOT-1]
realizes: [F-MOT-1.UC-1, F-MOT-1.UC-3]
satisfies: [F-MOT-1.AC1, F-MOT-1.AC2, F-MOT-1.AC4, F-MOT-1.AC5]
screens: [DLG-MOTION-01, SCR-MOTION-02]
flow: FL-MOTION-01
source: [SRC-15#p9, SRC-16#p16, SRC-27#p14, SRC-27#p16, SRC-27#p18]
hash: 7f29580d22f0
pins: [definition@0.3.0, design@0.4.8]
---

G1: Get two gears that mesh, turn and can be driven (SRC-15's UC-09).
P1: The Motion tool set is on.
T1: The member clicks Gear, then Pair.
S1: The member picks a face, or two existing shafts, in the Gear pair panel (DLG-MOTION-01).
S2: The member sets Ratio 3 : 1 and Tooth size Medium and sees 20 and 60 teeth, 40 mm apart.
S3: The member drags the pinion around the large gear and clicks OK.
S4: Both gears appear with their revolute joints and the link already in the Joints list.
S5: The member right-clicks the pinion and chooses Drive this gear, then NEMA 17.
S6: In Assembly the member clicks the link, then Check mesh (SCR-MOTION-02).
X1: S2 — no whole-tooth pair fits between the shafts → the nearest ratios and other tooth sizes are offered as buttons.
X2: S2 — the pinion has fewer teeth than can be printed → the field says "At least 12 teeth" and OK is unavailable.
X3: S5 — the motor does not fit under the pinion → the motor is shown in red with the part it hits, and Other side is offered.
X4: S6 — teeth collide → the angle is shown, with More backlash and Move apart.
O1: Two gears, two joints, one link and, if chosen, a motor with its slots are stored as one step that can be undone.
