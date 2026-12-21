---
id: UC-MODEL-06
title: Round and bevel edges
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
persona: all
serves: [F-FEAT-3]
realizes: [F-FEAT-3.UC-1, F-FEAT-3.UC-2]
satisfies: [F-FEAT-3.AC1, F-FEAT-3.AC2, F-FEAT-3.AC3, F-FEAT-3.AC4, F-FEAT-3.AC5, F-FEAT-3.AC6]
screens: [SCR-MODEL-06]
source: [SRC-18#p24, SRC-19#p14, SRC-22#p8, SRC-24#p6, SRC-25#p10]
hash: 28872523540b
pins: [definition@0.8.1, design@0.13.4]
---

G1: Give several sets of edges their own radius or bevel in one step.
P1: The part has a solid body.
T1: The member presses F (Fillet) or C (Chamfer).
S1: The member clicks an edge; the whole smooth chain is picked as group A (SCR-MODEL-06).
S2: The member types the radius, or =name.
S3: The member clicks Add group and picks more edges as group B.
S4: The member presses Enter; one step appears in the history.
X1: S1 — all inside corners are wanted → the member clicks "Inside corners".
X2: S1 — only one edge of a chain is wanted → the member switches "Tangent chain" off.
X3: S2 — the radius is too large → red ghost and "Too large for this edge · Try 1.5 mm".
X4: S3 — B must equal A → the member sets "Same as A".
X5: S4 — three rounds meet in a pinched corner → the member sets Corners to "Smooth blend" first.
O1: One step holds all groups; each value can be edited or named later.
<!-- file: prose.md -->
Groups keep the history short: one step for all the rounds of a part.
