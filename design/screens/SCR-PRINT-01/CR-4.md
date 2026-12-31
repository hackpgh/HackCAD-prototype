---
id: SCR-PRINT-01.CR-4
target: SCR-PRINT-01
kind: correction
version: pending
date: 2026-12-30
issue: "#418"
summary: the texts about placed parts belong to states, not to elements that are always there (#418)
pins: [definition@0.12.4]
from: 3578e7a33714
to: e0ac0848d5fb
---

## Clauses

@ E3 edit
~ Bodies list | bodies with the print process | name, swatch, quantity, and "fits" or "too big"; the quantity is as often as the part is placed until the member chooses [-one, and the line below it says "As placed in Assembly: ‹n›", "Assembly needs ‹n›" or "Not counted in Assembly"-]{+one+}
@ S6 insert after S5
+ state parts placed: the project has placed parts → a line below the quantity of the body says "As placed in Assembly: ‹n›", "Assembly needs ‹n›" when the member chose another number, or "Not counted in Assembly" for a part that is not placed

## Files

(none)
