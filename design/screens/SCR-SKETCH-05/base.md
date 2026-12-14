---
id: SCR-SKETCH-05
title: Text panel
status: active
version: 0.1.0
rev: 0
area: SKETCH
serves: [F-SKT-9]
satisfies: [F-SKT-9.AC1, F-SKT-9.AC2]
source: [SRC-18#p18, SRC-23#p12]
maturity: draft
hash: c36cc26ca789
pins: [definition@0.2.0]
---

E1: Words field | "Type your text" | one line; the canvas shows the outlines as they are typed
E2: Font | the built-in fonts, then the fonts installed on this computer, each shown in itself | remembers the last choice
E3: Height field | the height of a capital letter (SCR-PARAM-02) | accepts a parameter
E4: Align | Left · Centre · Right | which part of the line sits on the anchor point
E5: OK and Cancel | fixed labels, at the bottom of the panel | OK places the text; Cancel leaves the sketch as it was
S1: state empty: no words → OK is disabled; the canvas shows a blinking insertion mark
S2: state missing letter: the font lacks a character → "ß isn't in this font; shown in the built-in font"
S3: state font not installed: an existing text whose font is missing → the outlines stay as saved, with "This computer doesn't have Futura. Pick another font to change the words."
I1: entry: Text, then click in the canvas; or double-click existing text
I2: Enter is OK, Esc is Cancel
A1: the outlines carry the typed words as their accessible name
<!-- file: prose.md -->
The panel of the Text tool, also used to edit words that were placed earlier.
