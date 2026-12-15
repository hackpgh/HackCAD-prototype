---
id: UC-SHELL-04
title: Look around and inside a model
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-VIEW-1, F-VIEW-2, F-VIEW-3]
realizes: [F-VIEW-1.UC-1, F-VIEW-1.UC-2, F-VIEW-2.UC-1, F-VIEW-3.UC-1]
satisfies: [F-VIEW-1.AC1, F-VIEW-1.AC3, F-VIEW-2.AC1, F-VIEW-3.AC2]
persona: [all]
screens: [SCR-SHELL-06, SCR-SHELL-07]
flow: FL-SHELL-04
source: [SRC-20#p13, SRC-18#p28, SRC-16#p34]
hash: d101da13fa73
pins: [definition@0.3.0, design@0.4.8]
---

G1: See and select the right place, outside, underneath or inside.
P1: A project with at least one body is open.
T1: The member needs a face, an edge or a measurement that is not in view.
S1: The member drags to orbit, or clicks a face of the view cube in SCR-SHELL-06.
S2: For the underside, the member clicks "Bottom"; the label, marker and ghosts appear.
S3: For a hidden part, the member chooses "X-ray" in the display menu.
S4: For a wall or gap, the member chooses View ▸ Section and drags the plane in SCR-SHELL-07.
S5: The member points at the wanted face until it lights up, and clicks it.
X1: S4 — the plane misses the model → the panel says so and the model stays whole
X2: S4 — the picked face is curved → the panel asks for a flat one
O1: The wanted geometry is selected or has been inspected; the model and its history are unchanged.
<!-- file: prose.md -->
Looking never changes the model. The four ways of seeing (turn, flip, x-ray, slice) can be combined.
