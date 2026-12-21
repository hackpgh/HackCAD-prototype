---
id: UC-MODEL-10
title: Run a profile around edges
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
persona: all
serves: [F-FEAT-9, F-FEAT-1]
realizes: [F-FEAT-9.UC-1, F-FEAT-1.UC-2]
satisfies: [F-FEAT-9.AC1, F-FEAT-9.AC2, F-FEAT-9.AC3, F-FEAT-1.AC5, F-FEAT-1.AC6]
screens: [SCR-MODEL-12, SCR-MODEL-13]
source: [SRC-25#p5, SRC-25#p7, SRC-25#p9, SRC-24#p10]
hash: e7080b80fae4
pins: [definition@0.10.2, design@0.15.10]
---

G1: The same shape along every picked edge, or along a path.
P1: A profile sketch exists.
T1: The member clicks Edge profile, or Sweep, Revolve or Loft.
S1: The member picks the profile, then the edges (SCR-MODEL-12); the ghost runs around them.
S2: The member sets Operation to Cut, Join or New body, and a Fit if the shape must match another.
S3: The member presses Enter.
S4: For a free path, an axis or a second profile, the member uses Sweep, Revolve or Loft instead (SCR-MODEL-13).
X1: S1 — the profile does not touch the first edge → HackCAD moves it to the edge and shows the point used for the alignment.
X2: S2 — an inside corner is tighter than the profile → red ghost at that corner, "Profile too wide for this corner".
O1: The edges carry the profile; redrawing it changes every place where it is used.
<!-- file: prose.md -->
Edge profile replaces "make a plane, sketch, set up a path, sweep" with "pick the profile, pick the edges".
