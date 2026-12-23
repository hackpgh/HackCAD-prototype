---
id: SCR-PRINT-02.CR-2
target: SCR-PRINT-02
kind: correction
version: pending
date: 2026-12-23
issue: "#50"
summary: "as built (#50): one Use this button under the cards; a click marks a card, the recommended one is marked first, Enter or a double click uses it; a picked face becomes the first card, marked"
pins: [definition@0.11.2]
from: e6da945e37f2
to: 2d017556b0b9
---

## Clauses

@ E4 replace
- Use this | the selected card | commits
+ Use this | the marked card | one button under the cards, grey until a card is marked; commits the marked card as one step of undo
@ E5 edit
~ Pick a face | — | the member clicks any flat face to lay it on the bed; it is added as [-a-]{+the first+} card{+ and marked+}
@ I3 replace
- Enter uses the selected card; Esc keeps the orientation the body had
+ a click (or Tab to it) marks a card, and the recommended one is marked when the cards appear; Enter, a double click or "Use this" uses the marked card; Esc keeps the orientation the body had

## Files

(none)
