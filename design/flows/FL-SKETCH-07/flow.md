---
id: FL-SKETCH-07
title: Put words on a panel
status: active
version: 0.17.4
rev: 1
maturity: draft
area: SKETCH
serves: [F-SKT-9]
realizes: [UC-SKETCH-07]
hash: a58645b9ba50
pins: [definition@0.12.4]
refs: [SCR-SKETCH-05]
---

N1: start "The member clicks Text on the sketch toolbar" [SCR-SKETCH-05] → N2
N2: action "Click where the text starts and type STOP (SCR-SKETCH-05)" [SCR-SKETCH-05] → N3
N3: decision "the field is empty?" → N8 "yes" | N4 "no"
N4: action "Pick a font and type a height. The outlines update as each is changed" → N5
N5: decision "the font lacks a letter?" → N9 "yes" | N6 "no"
N6: action "Click OK. The text can be dimensioned and aligned by its anchor point" → N7
N7: end "The letters are closed regions. Double-clicking the text opens the same panel…"
N8: end "OK is disabled until a letter is typed"
N9: end "that letter is drawn in the built-in font and named under the field"
