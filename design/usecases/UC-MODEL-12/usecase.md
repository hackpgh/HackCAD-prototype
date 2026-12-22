---
id: UC-MODEL-12
title: Add a clip, hinge, spring or light window
status: active
version: 0.16.7
rev: 1
area: MODEL
maturity: draft
persona: all
serves: [F-FEAT-12]
realizes: [F-FEAT-12.UC-1, F-FEAT-12.UC-2]
satisfies: [F-FEAT-12.AC1, F-FEAT-12.AC2, F-FEAT-12.AC3, F-FEAT-12.AC4]
screens: [SCR-MODEL-15]
flow: FL-MODEL-11
source: [SRC-24#p9, SRC-24#p19]
hash: 92e3948fd331
pins: [definition@0.11.2, design@0.16.15]
refs: [SCR-MODEL-15]
---

G1: A printed mechanism or window with the right gaps.
P1: Two bodies, or a body with an opening, exist in a printed part.
T1: The member opens the Print features group on the toolbar.
S1: The member picks Snap fit, Living hinge, Spring or Diffuser (SCR-MODEL-15).
S2: The member picks the two bodies, or the edge of the opening.
S3: The member checks the few values, which are filled in from the printer, and presses Enter.
X1: S3 — a section is thinner than the printer can make → red ghost and "Thinnest this printer can make is 0.4 mm".
X2: S3 — no test piece has been printed for this printer → a Test fit button is offered next to Clearance.
O1: Both bodies have matching geometry in one step.
