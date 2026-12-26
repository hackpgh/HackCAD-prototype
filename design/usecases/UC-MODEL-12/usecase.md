---
id: UC-MODEL-12
title: Add a clip, hinge, spring or light window
status: active
version: 0.17.1
rev: 2
area: MODEL
maturity: draft
persona: all
serves: [F-FEAT-12]
realizes: [F-FEAT-12.UC-1, F-FEAT-12.UC-2]
satisfies: [F-FEAT-12.AC1, F-FEAT-12.AC2, F-FEAT-12.AC3, F-FEAT-12.AC4]
screens: [SCR-MODEL-15]
flow: FL-MODEL-11
source: [SRC-24#p9, SRC-24#p19]
hash: 3c8798241d20
pins: [definition@0.12.1]
refs: [SCR-MODEL-09, SCR-MODEL-15]
---

G1: A printed mechanism or window with the right gaps.
P1: Two bodies, or a body with an opening, exist in a printed part.
T1: The member clicks the Print features tool on the 3D-print toolbar.
S1: Under Make, the member picks Snap fit, Living hinge, Spring or Diffuser (SCR-MODEL-15).
S2: The member picks the two bodies, or the edge of the opening.
S3: The member checks the few values, which are filled in from the printer, and presses Enter.
X1: S3 — a section is thinner than the printer can make → red ghost and "Thinnest this printer can make is 0.4 mm".
X2: S3 — the gap has not been tried on this printer → Test fit beside Clearance opens the Fit tool to print test pieces (SCR-MODEL-09).
O1: Both bodies have matching geometry in one step.
