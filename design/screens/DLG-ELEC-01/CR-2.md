---
id: DLG-ELEC-01.CR-2
target: DLG-ELEC-01
kind: revision
version: pending
date: 2026-12-28
issue: 116
summary: "as built (#116): the dialog also opens from the other board tools while the project has no board, and cards that are not built yet are off"
pins: [definition@0.12.3]
from: 0d5cc71648df
to: a6af37d240c6
---

## Clauses

@ E2 edit
~ Continue | — | enabled once a card is picked; [-"Draw-]{+for+} [-a-]{+the+} [-board-]{+card+} [-here"-]{+of drawing it+} closes the dialog and opens the Board view on a millimetre grid with the outline tool active
@ S1 edit
~ state start: nothing picked → Continue is disabled and the [-hint-]{+line+} [-bar-]{+beside it+} reads "Pick how you want to make the board."
@ I1 replace
- entry: Board in the Electronics toolbar, or "Board" in command search
+ entry: Board in the Electronics toolbar, or "Board" in command search; also Place part, a part of the library, Route and Design check while the project has no board, with a line that says why
@ A1 edit
~ {+Tab and the +}arrow keys move between cards, Space picks, Enter continues; each card is announced with its name and its [-line-]{+line, and a card that is not built yet says so in its tooltip+}

## Files

(none)
