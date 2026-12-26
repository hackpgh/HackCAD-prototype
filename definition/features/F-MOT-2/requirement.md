---
id: F-MOT-2
title: Drag-to-test and motion studies
status: active
version: 0.2.0
rev: 0
page: FEAT.MOT
slot: features
order: 2
source: [SRC-15#p17, SRC-15#p22, SRC-15#p24, SRC-15#p28, SRC-15#p29, SRC-16#p17, SRC-18#p28, SRC-24#p18, SRC-27#p22]
requires: [F-MOT-1, F-ASM-3]
hash: fe6f17c72c24
pins: [definition@0.12.1]
---

G1: A member sees a mechanism run, and where it hits, before building it.
C1: Free joints can be dragged by hand, and linked parts follow (AS-4, Should).
C2: A study runs one cycle of the input, or chosen joints over time, and plots any joint value (AS-4, TU-7, Should).
C3: A scrubber under the plot moves the model to that moment (UF-75, Should).
C4: One action tests every joint to both limits, then all together (UF-19, Should).
C5: Collisions are checked throughout, including reference envelopes, and small clearances are reported (TU-7, Should; SRC-27#p22, step 21).
C6: A study can be run again after a parameter changes (TU-7, Should).
C7: Buttons can be checked when pressed, not only at rest (UF-65, Could).
AC1: Testing full travel runs the slide from 0 to 500 mm, the pan from -45° to 45°, then both together, reports no collisions, and warns that the camera comes within 12 mm of the idler end (SRC-27#p22, step 21) (UC-1).
AC2: One motor turn plots a 43° flap; after the rocker is shortened to 15 mm and the study run again it plots 51° (SRC-24#p18, step 17) (UC-2).
AC3: Moving the scrubber moves the model to the same moment as the plot's cursor (SRC-24#p18, step 17) (UC-2).
AC4: A mechanism that hits something stops at the first contact, names both parts and gives the time (SRC-16#p17) (UC-1).
AC5: Pressing a button in the check moves its cap by its travel and reports whether it binds or fails to reach the switch (UC-3).
