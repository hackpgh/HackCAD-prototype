---
id: R-SKT-042
title: Text in a sketch becomes outlines
status: active
version: pending
rev: 1
page: REQ.SKT
slot: reqs
order: 42
source: [F-SKT-9.C1, F-SKT-9.C2, F-SKT-9.AC1, F-SKT-9.AC2, F-SKT-9.AC3]
constrained_by: [A-DOC-1, A-EVAL-1, A-KERN-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-011, R-SKT-022]
design: [SCR-SKETCH-05]
hash: b75efd11b37e
pins: [specification@0.21.3]
refs: [A-DOC-1, A-EVAL-1, A-KERN-1, A-SOLV-1, A-UI-1]
---

C1: A-KERN-1 MUST turn one line of up to 200 characters in a chosen font and height into closed outlines, with inner outlines, such as that of O, as holes.
C2: A-KERN-1 MUST take the height as the height of a capital H in the font.
C3: A-SOLV-1 MUST treat a text as one rigid item with an anchor point and a rotation, which accept constraints and dimensions.
C4: A-DOC-1 MUST keep the words, the font's name, the height and the alignment, so that the text can be edited later, and store the outlines with them.
C5: A-DOC-1 MUST use the stored outlines when the font is not installed, and change them only when the member edits the text.
C6: A-EVAL-1 MUST rebuild the features that use a text's regions when its words change, and use all the regions of the new text.
C7: A-UI-1 MUST disable OK while the words are empty.
C8: A-UI-1 MUST draw a character that the font lacks in the built-in font, and name the character under the field.
C9: A-UI-1 MUST offer at least one built-in font that is the same on every computer, before the installed ones.
C10: A-UI-1 MUST accept a parameter or a formula for the height.
V1: The outlines of STOP are counted and measured, edited, and reopened on a computer without the font.
