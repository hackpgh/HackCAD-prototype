---
id: UC-ASM-04
title: Print the bill of materials
status: active
version: 0.16.7
rev: 1
maturity: draft
area: ASM
persona: [all]
serves: [F-ASM-3]
realizes: [F-ASM-3.UC-2, F-ASM-3.UC-3]
satisfies: [F-ASM-3.AC3, F-ASM-3.AC4, F-ASM-3.AC5]
screens: [SCR-ASM-03, SCR-ASM-01]
flow: FL-ASM-04
source: [SRC-27#p24, SRC-19#p26, SRC-22#p20]
hash: 6bedd15e60e1
pins: [definition@0.12.1, design@0.17.1]
refs: [SCR-ASM-01, SCR-ASM-03]
---

G1: Leave with one page of what to print, cut and buy.
P1: Every part has a process.
T1: The member clicks Print BOM.
S1: The list opens grouped by process with quantities and lengths (SCR-ASM-03).
S2: The member checks the cut list and clicks Print.
X1: S1 — a part has no process → it is listed first under Not decided, with a chip to set it.
X2: S2 — the list is longer than a page → it continues with the group heading repeated, and the page count is shown.
X3: S1 — the member wants to find these parts in the model → Show in tree filters the tree to the group's process (SCR-ASM-01).
O1: A printed page or PDF; the project is not changed.
