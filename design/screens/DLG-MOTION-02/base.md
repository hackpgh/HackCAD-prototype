---
id: DLG-MOTION-02
title: Belt drive
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-1]
satisfies: [F-MOT-1.AC3]
hash: b1fc59fb202f
pins: [definition@0.2.0]
---

E1: Pulley, Idler, Clamp on | picks | Three picks in order, each named when it is made
E2: Belt | library | Open belt with clamp, or Closed loop
E3: Ratio | result | "40 mm per motor turn"
E4: Length | result | Loop 1,370 mm, and Buy 1,450 mm
E5: For the firmware | motor and microstepping | "80 steps per mm" with a microstepping list, 1/16 by default
E6: Idler move | closed loop | "Move the idler 2.0 mm away from the motor" with Move it
S1: state picking: → the next pick is named, such as "Now click the idler"
S2: state not lined up: → "The pulleys are 3 mm out of line" with Line up pulleys
S3: state blocked: → the part that the belt passes through is named and drawn in red
I1: entry: Belt drive in the Motion tools or the Links menu
A1: Results are read as one sentence when they change
<!-- file: prose.md -->
Three clicks give a belt that fits, its length and the numbers for the firmware.
