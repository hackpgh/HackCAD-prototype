---
id: UC-MOTION-02
title: Lay out a belt drive
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
persona: [all]
serves: [F-MOT-1]
realizes: [F-MOT-1.UC-2, F-MOT-1.UC-4]
satisfies: [F-MOT-1.AC3, F-MOT-1.AC6]
screens: [DLG-MOTION-02, SCR-MOTION-02]
source: [SRC-15#p9, SRC-16#p17, SRC-27#p5, SRC-27#p13, SRC-22#p17]
hash: 0649960d5115
pins: [definition@0.3.0, design@0.4.8]
---

G1: Connect a motor to a sliding part with a belt, or a screw (SRC-15's UC-14).
P1: A rail and a carriage with a slider joint exist.
T1: The member drags a motor near a rail end.
S1: The motor snaps to the rail end; the member chooses Belt side: Back and drags the offset if needed (SCR-MOTION-02).
S2: The member turns on Add pulley: GT2 20T on shaft and clicks Place.
S3: The member clicks Belt drive, then the motor's pulley, the idler and the carriage (DLG-MOTION-02).
S4: The panel shows 40 mm per motor turn, the loop length, the length to buy and the steps per mm; the member clicks OK.
X1: S3 — a closed belt is chosen and no stock length fits → the nearest stock length is used, with how far to move the idler.
X2: S3 — the pulleys are not in one plane → the panel gives the offset and offers Line up pulleys.
X3: S3 — the belt would pass through a part → the part is named and the belt is drawn in red.
X4: S3 — the axis uses a lead screw or rack → the member picks Lead screw or Rack in Links instead, and its pitch is read from the part.
O1: The belt, its clamp and the link are stored, and the belt is on the BOM with its cut length.
<!-- file: prose.md -->
The steps per mm shown here are the ones that the firmware export uses later.
