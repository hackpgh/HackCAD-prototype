---
id: UC-MODEL-08
title: Make a hole, a socket or a fit
status: active
version: 0.1.0
rev: 0
area: MODEL
maturity: draft
persona: all
serves: [F-FEAT-5, F-FEAT-8]
realizes: [F-FEAT-5.UC-1, F-FEAT-8.UC-1, F-FEAT-8.UC-2]
satisfies: [F-FEAT-5.AC1, F-FEAT-5.AC3, F-FEAT-5.AC4, F-FEAT-5.AC6, F-FEAT-8.AC1, F-FEAT-8.AC3, F-FEAT-8.AC4]
screens: [SCR-MODEL-08, SCR-MODEL-09]
flow: FL-MODEL-04
source: [SRC-20#p10, SRC-20#p11, SRC-22#p8, SRC-27#p7, SRC-27#p15]
hash: b8beab6b58dd
pins: [definition@0.10.2, design@0.15.10]
---

G1: An opening that fits a chosen screw, insert or part.
P1: The part has a body with a face.
T1: The member presses H, or selects a hole or part and clicks Fit.
S1: The member clicks the face where the hole goes and types X and Y if needed (SCR-MODEL-08).
S2: The member picks the type and the screw or insert; diameters and depth fill in.
S3: The member sets the depth or Through and presses Enter.
S4: To fit a part, the member picks the hole or socket, then the part that goes in, and a fit name (SCR-MODEL-09).
S5: The enlarged section of the gap opens.
S6: The member clicks Test fit, prints the ring, and picks the size that felt right; the printer's value is saved.
X1: S4 — a pocket shaped like the part is wanted → Socket on the Extrude panel, with depth and fit.
X2: S4 — no printer is chosen → the built-in defaults are used, and the panel says so with a link to choose a printer.
X3: S6 — the member is content with the default → Test fit is skipped.
O1: The opening follows the screw, the part and the printer's value.
