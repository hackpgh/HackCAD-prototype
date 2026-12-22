---
id: UC-SHELL-04
title: Look around and inside a model
status: active
version: 0.14.0
rev: 3
maturity: draft
area: SHELL
serves: [F-VIEW-1, F-VIEW-2, F-VIEW-3]
realizes: [F-VIEW-1.UC-1, F-VIEW-1.UC-2, F-VIEW-2.UC-1, F-VIEW-3.UC-1, F-VIEW-1.UC-3]
satisfies: [F-VIEW-1.AC1, F-VIEW-1.AC3, F-VIEW-1.AC5, F-VIEW-1.AC7, F-VIEW-1.AC16, F-VIEW-2.AC1, F-VIEW-3.AC2]
persona: [all]
screens: [SCR-SHELL-06, SCR-SHELL-07]
flow: FL-SHELL-04
source: [SRC-41, SRC-20#p13, SRC-18#p28, SRC-16#p34, SRC-34]
hash: 4fb50f39d460
pins: [definition@0.11.2, design@0.16.15]
refs: [SCR-SHELL-04, SCR-SHELL-06, SCR-SHELL-07]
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
X3: S1 — the part has features on many sides → the member shows the axis widget with the switch under the cube, drags it to turn the part over or tilt it, and clicks an axis ball to go back to an upright view (SCR-SHELL-06.I10, SCR-SHELL-06.I11)
X4: S1 — no middle button, such as on a trackpad → the member drags to orbit and drags with Option (Alt) to pan, moves two fingers sideways to pan and up or down to zoom, scrolls with Option (Alt) to orbit, or turns on "Orbit" or "Pan" and drags (SCR-SHELL-06.I8, SCR-SHELL-06.I9, SCR-SHELL-06.I13, SCR-SHELL-06.I16)
X5: S5 — the grid on the ground plane is in the way → View ▸ Show grid turns it off (SCR-SHELL-06.E13, SCR-SHELL-06.I15); its step in the project's units shows in the status bar (SCR-SHELL-04.E2).
O1: The wanted geometry is selected or has been inspected; the model and its history are unchanged.
