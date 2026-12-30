---
id: SCR-SKETCH-05
title: Text panel
status: active
version: 0.17.4
rev: 2
area: SKETCH
serves: [F-SKT-9]
satisfies: [F-SKT-9.AC1, F-SKT-9.AC2]
source: [SRC-18#p18, SRC-23#p12]
maturity: draft
hash: f87250bd695a
pins: [definition@0.12.4, design@0.17.4]
refs: [SCR-PARAM-02]
---

E1: Words field | "Type your text" | one line of up to 200 characters; the canvas shows the outlines as they are typed
E2: Font | the built-in fonts, then the fonts installed on this computer, each shown in itself | remembers the last choice
E3: Height field | the height of a capital letter (SCR-PARAM-02) | accepts a parameter
E4: Align | Left · Centre · Right | which part of the line sits on the anchor point
E5: OK and Cancel | fixed labels, at the bottom of the panel | OK places the text and ends the tool; Cancel leaves the sketch as it was; the list of rules is hidden while the panel is open
S1: state empty: no words → OK is disabled; the canvas shows a blinking insertion mark
S2: state missing letter: the font lacks a character → its name under the field: "ß isn't in this font; shown in the built-in font"
S3: state font not installed: an existing text whose font is missing → the outlines stay as saved, with "This computer doesn't have Futura. Pick another font to change the words."
I1: entry: Text, then click in the canvas, where another click moves the new text; or double-click existing text
I2: Enter is OK, Esc is Cancel
I3: a click on a finished text picks it: dragging moves it, Delete removes it with its line; it is turned by the angle of its line, which takes dimensions and rules like any other
A1: the text is named by its words wherever the sketch lists it, such as "Text · POCKET"
