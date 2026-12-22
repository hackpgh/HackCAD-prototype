---
id: UC-HELP-03
title: Repair a failed step
status: active
version: 0.1.0
rev: 0
maturity: draft
area: HELP
serves: [F-APP-4]
realizes: [F-APP-4.UC-2]
satisfies: [F-APP-4.AC2, F-APP-4.AC3]
persona: [all]
screens: [SCR-SHELL-02, SCR-HELP-03]
flow: FL-HELP-03
source: [SRC-16#p13, SRC-16#p14, SRC-15#p9]
hash: 8d001a5b9bb0
pins: [definition@0.11.2, design@0.16.15]
---

G1: Understand why a step failed and get the model building again.
P1: The project has a fillet that depends on an earlier sketch.
T1: A change makes the fillet impossible.
S1: The feature turns red in SCR-SHELL-02, later ones turn grey, and the last good model stays in view.
S2: SCR-HELP-03 says "Fillet too large for this edge", gives the measured cause and offers "Try 1.5 mm" and "Edit fillet".
S3: The member clicks "Try 1.5 mm"; the model rebuilds and the card closes.
X1: S2 — the edge no longer exists → the coach asks for it again and highlights the closest match
X2: S3 — the member wants to continue first → "Suppress" skips the feature for now
X3: S3 — the member closes the card → the feature stays red and other work can go on
O1: The model builds to the end of its history, or the failed step is knowingly skipped.
