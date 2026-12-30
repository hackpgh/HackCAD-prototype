---
id: UXR-CAM-001
title: The safe choice is the default
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
serves: [F-CAM-5, F-CAM-6]
satisfies: [F-CAM-5.AC3]
applies_to: [DLG-CAM-03, DLG-CAM-04, SCR-CAM-02]
source: [SRC-16#p33]
hash: 0ae373b21fbc
pins: [definition@0.12.4, design@0.17.4]
---

C1: Where a choice can hurt someone or damage a machine, the safe choice MUST be the default, and the other choice MUST say in its own words what will happen.
C2: A blocked action MUST list every reason at once, each with a button that opens the place to fix it.
C3: The interface MUST NOT offer a way to post past a block.
V1: Walk each CAM dialog with only the Enter key: no file that cuts is ever written on a first job.
