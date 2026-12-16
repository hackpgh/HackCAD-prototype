---
id: SCR-SKETCH-02.CR-2
target: SCR-SKETCH-02
kind: correction
version: 0.8.2
date: 2026-12-15
issue: "#17"
summary: "as built (#17): Constrain works, the filter keeps the marks of a conflict, the hint bar names the rules that fight, and the words of the list and the picker"
pins: [definition@0.4.3]
from: 1777d18b280c
to: 2427f25ca960
---

## Clauses

@ A1 replace
- rows are a list with the sentence as the accessible name; the eye and bin read "Hide mark" and "Remove rule"
+ rows are a list with the sentence as the accessible name, and "fights another rule" after it in a conflict; the eye reads "Hide mark" or "Show mark" and the bin "Remove rule"; the arrow keys move through the list, Enter chooses a row and Delete removes its rule

## Files

(none)
