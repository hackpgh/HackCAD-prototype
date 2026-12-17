---
id: R-SKT-024
title: Three ways out of a clash
status: active
version: 0.10.15
rev: 2
page: REQ.SKT
slot: reqs
order: 24
source: [F-SKT-5.C2, F-SKT-5.AC2, F-SKT-5.AC4, F-SKT-5.AC6, F-SKT-5.AC7]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-023]
design: [DLG-SKETCH-03.E3, DLG-SKETCH-03.E4, DLG-SKETCH-03.E5, DLG-SKETCH-03.S2, DLG-SKETCH-03.I1, DLG-SKETCH-03.I3]
hash: 27ef48f4495a
pins: [specification@0.10.1]
refs: [A-DOC-1, A-SOLV-1, A-UI-1]
---

C1: A-UI-1 MUST offer Keep new, Keep old and, for a dimension, Make it a reference, each naming its result.
C2: A-DOC-1 MUST on Keep new remove one constraint of the clashing set, or the fewest found where no single one settles the clash, and add the new one, and name each one it removes on the button. Constraints that are one row of the list MUST go together.
C3: A-UI-1 MUST propose the most recently added constraint of the set for removal, and let the member pick another one of the set.
C4: A-DOC-1 MUST on Keep old discard the new constraint, or restore the former value of a changed one.
C5: A-DOC-1 MUST on Make it a reference keep the new dimension as a reference that shows the measured value in brackets and is not enforced.
C6: A-UI-1 MUST preview the resulting geometry as a ghost while a choice is hovered.
C7: A-DOC-1 MUST record the choice as one undo step that returns to the sketch as it was before the new constraint was added.
C8: A-SOLV-1 MUST solve the sketch that each way out would leave before the card offers it, so that no rule is left unmet when it is chosen, and MUST find at least one way for each clash that it explains.
V1: Each choice is applied to the same clash, and the constraints and geometry are compared.
