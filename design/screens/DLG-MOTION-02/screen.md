---
id: DLG-MOTION-02
title: Belt drive
status: active
version: pending
rev: 3
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-1]
satisfies: [F-MOT-1.AC3]
hash: 53f1fcac4413
pins: [definition@0.12.4]
---

E1: Pulley, Idler, Clamp on | picks | Three picks in order, each named when it is made; a click on a name picks that one again
E2: Belt | member | "Open belt with clamp", or "Closed loop", which needs no clamp when the idler turns a shaft
E3: Ratio | result | "40 mm per motor turn"
E4: Length | result | "Loop 1370 mm" and "Buy 1450 mm", or "Buy the closed loop of 232 mm"
E5: For the firmware | motor and microstepping | "80.00 steps per mm" with a "Microstepping" list, 1/16 by default
E6: Idler move | closed loop | "Move the idler 2.0 mm away from the motor" with "Move it"
E7: Closed loop of | closed loop | The nearest closed loop of the library, or the length of one that the member has
E8: Idler slot ± | closed loop | How far the idler can be moved to each side; a loop that needs more is refused. 0 stands for no slot given, and then nothing is refused
S1: state picking: → the next pick is named, such as "Now click the idler"
S2: state not lined up: → "The pulleys are 3 mm out of line" with "Line up pulleys", which moves the idler along its shaft
S3: state blocked: → "The belt runs into Post, drawn in red."; the belt can still be made
I1: entry: "Belt drive" in the Links menu, or "Change the belt" at its link, where the pulleys and the clamp are fixed
A1: Results are read as one sentence when they change
