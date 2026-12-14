---
id: DLG-MOTION-05
title: Mirror mechanism
status: active
version: 0.1.0
rev: 0
maturity: draft
area: MOTION
kind: Panel
serves: [F-MOT-3]
satisfies: [F-MOT-3.AC5]
hash: 353cfb6b14d4
pins: [definition@0.2.0]
---

E1: What is copied | selection | Bodies, joints and drive with their counts, such as "3 bodies, 4 joints, 1 motor"
E2: Mirror about | plane pick | Standard planes or a face
E3: Shared input | - | On by default: "Both sides turn with the same motor"
S1: state shaft missing: the mirrored crank has no shaft → "The motor has a shaft on one side only" and E3 turned off
I1: entry: Mirror mechanism on a selected mechanism
A1: The counts are read when the panel opens
<!-- file: prose.md -->
Copies a whole mechanism in one step, joints and drive included.
