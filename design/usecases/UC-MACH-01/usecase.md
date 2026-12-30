---
id: UC-MACH-01
title: A plate with toleranced holes
status: active
version: 0.16.7
rev: 2
maturity: draft
area: MACH
persona: all
serves: [F-MACH-1, F-MACH-2, F-MACH-3, F-MACH-4]
realizes: [F-MACH-1.UC-1, F-MACH-2.UC-1, F-MACH-3.UC-1, F-MACH-4.UC-1]
satisfies: [F-MACH-1.AC1, F-MACH-1.AC2, F-MACH-1.AC3, F-MACH-2.AC1, F-MACH-2.AC2, F-MACH-2.AC3, F-MACH-2.AC4, F-MACH-3.AC1, F-MACH-3.AC2, F-MACH-3.AC3, F-MACH-3.AC4, F-MACH-4.AC1, F-MACH-4.AC2, F-MACH-4.AC3]
screens: [SCR-MACH-01, SCR-MACH-02, SCR-MACH-03, SCR-MACH-04]
flow: FL-MACH-02
source: [SRC-15#p9, SRC-16#p23, SRC-16#p24, SRC-22#p8]
hash: f70d5258ee70
pins: [definition@0.12.4, design@0.17.4]
refs: [SCR-MACH-01, SCR-MACH-02, SCR-MACH-03, SCR-MACH-04, UC-15]
---

G1: Give a plate everything the shop must know (SRC-15#p9 UC-15).
P1: A Machining project is open.
T1: The member opens the Metal stock shelf.
S1: On SCR-MACH-01 the member drags in a plate and types its length.
S2: The member presses H; on SCR-MACH-03 picks Tapped, M5 × 0.8 and clicks four points.
S3: The member selects a bore; on SCR-MACH-02 picks Press or H7 and reads the limits.
S4: On SCR-MACH-04 the member marks the faces that will be machined.
S5: The member makes the shop drawing.
X1: S2 — the drill would come out of the other side → the panel offers a through hole
X2: S3 — the bore is larger than 120 mm → the member types limits instead
O1: A part with stock, threads, limits and machined faces, all of which the drawing shows.
