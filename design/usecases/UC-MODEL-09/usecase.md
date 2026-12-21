---
id: UC-MODEL-09
title: Repeat, mirror and combine
status: active
version: 0.16.7
rev: 1
area: MODEL
maturity: draft
persona: all
serves: [F-FEAT-6]
realizes: [F-FEAT-6.UC-1, F-FEAT-6.UC-2, F-FEAT-6.UC-3, F-FEAT-6.UC-4]
satisfies: [F-FEAT-6.AC1, F-FEAT-6.AC2, F-FEAT-6.AC3, F-FEAT-6.AC4, F-FEAT-6.AC6]
screens: [SCR-MODEL-11]
flow: FL-MODEL-08
source: [SRC-25#p6, SRC-25#p11, SRC-27#p9]
hash: 53c1004360dd
pins: [definition@0.11.1, design@0.16.6]
refs: [SCR-MODEL-11]
---

G1: Make copies that follow the original.
P1: A step or body exists.
T1: The member selects it and clicks Pattern or Mirror.
S1: The member chooses Linear, Circular or Along path and types the counts and spacing, or =name (SCR-MODEL-11).
S2: The member ticks "Merge into one body" if the copies belong together, and presses Enter.
S3: For Mirror, the member picks a plane or a part's "Mid-plane"; "Keep linked" is on.
X1: S1 — the copies should fill the space → Spacing "Fit evenly".
X2: S3 — the copy is a motor mount that should hold an idler → right-click the copy ▸ "Make this an idler end".
X3: S3 — the plane lies inside the body and Merge is on → the result is one symmetrical body.
O1: One step holds the copies; changing the original changes them.
