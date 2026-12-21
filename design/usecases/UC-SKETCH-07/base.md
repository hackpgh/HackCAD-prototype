---
id: UC-SKETCH-07
title: Put words on a panel
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-9]
realizes: [F-SKT-9.UC-1]
satisfies: [F-SKT-9.AC1, F-SKT-9.AC2]
persona: all
screens: [SCR-SKETCH-05]
source: [SRC-18#p18, SRC-23#p12, SRC-24#p22]
maturity: draft
hash: 1522cadfcdde
pins: [definition@0.3.0, design@0.4.8]
---

G1: Put readable labels on a face as outlines.
P1: A sketch is open on the panel's face.
T1: The member clicks Text on the sketch toolbar.
S1: Click where the text starts and type STOP (SCR-SKETCH-05).
S2: Pick a font and type a height. The outlines update as each is changed.
S3: Click OK. The text can be dimensioned and aligned by its anchor point.
X1: S1 — the field is empty → OK is disabled and the hint bar says "Type the words first".
X2: S2 — the font lacks a letter → that letter is drawn in the built-in font and named under the field.
O1: The letters are closed regions. Double-clicking the text opens the same panel again.
<!-- file: prose.md -->
Engraving or raising the letters is a separate feature that uses the text's regions.
