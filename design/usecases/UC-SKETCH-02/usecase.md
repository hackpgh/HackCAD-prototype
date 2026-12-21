---
id: UC-SKETCH-02
title: Make a sketch fully defined
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-3, F-SKT-4]
realizes: [F-SKT-3.UC-1, F-SKT-3.UC-2, F-SKT-4.UC-1]
satisfies: [F-SKT-3.AC2, F-SKT-3.AC3, F-SKT-3.AC4, F-SKT-4.AC1, F-SKT-4.AC2, F-SKT-4.AC3]
persona: all
screens: [SCR-SKETCH-01, SCR-SKETCH-02, DLG-SKETCH-02]
flow: FL-SKETCH-02
source: [SRC-15#p39, SRC-15#p40, SRC-18#p6, SRC-18#p7, SRC-18#p9]
maturity: draft
hash: fead5cb58d6e
pins: [definition@0.10.2, design@0.15.11]
---

G1: See what can still move and add just what is needed to stop it.
P1: A sketch is open and some of its lines are blue.
T1: The status bar reads "2 things free: height, position".
S1: Click the status bar text. The free items are highlighted, and arrows show how each can move.
S2: Select an item and press Space. A short list shows only the rules that fit, most likely first (DLG-SKETCH-02).
S3: Pick a rule, or add a dimension with D. The status bar counts down.
S4: Right-click the sketch and choose Lock position. The sketch is pinned to the origin.
S5: Read the rules in the Constraints list on the right; hide a glyph with the eye or remove a rule with the bin (SCR-SKETCH-02).
X1: S3 — the new rule clashes with another → UC-SKETCH-03.
X2: S3 — the rule is already implied → it is dropped with a brief note in the hint bar.
X3: S4 — the member leaves the sketch partly free → Finish sketch works, and the sketch's history step shows a blue dot.
O1: The sketch is black with solid handles and the status bar reads "Fully defined".
