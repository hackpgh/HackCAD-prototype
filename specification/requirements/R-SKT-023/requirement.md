---
id: R-SKT-023
title: A clash is explained before anything changes
status: active
version: 0.10.26
rev: 3
page: REQ.SKT
slot: reqs
order: 23
source: [F-SKT-5.C1, F-SKT-5.C3, F-SKT-5.C5, F-SKT-5.AC1, F-SKT-5.AC5]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-001, R-SKT-017]
design: [DLG-SKETCH-03.E1, DLG-SKETCH-03.E2, DLG-SKETCH-03.E7, DLG-SKETCH-03.S1, SCR-SKETCH-01.S4]
hash: 99c9506cdcb3
pins: [specification@0.10.1]
refs: [A-DOC-1, A-SOLV-1, A-UI-1]
---

C1: A-SOLV-1 MUST detect, before applying a new or changed constraint, that it cannot hold together with the existing ones.
C2: A-SOLV-1 MUST return a smallest set of existing constraints that clash with the new one, so that removing any one of the set settles the clash; where no single constraint does, it MUST return the fewest that it finds to have to go together.
C3: A-SOLV-1 MUST describe the clash in one sentence that gives both values: "Width is 50, but the two halves are 30 + 30 = 60" when the set is a chain of lengths, and otherwise "‹new rule›, but ‹existing rules joined with "and"›".
C4: A-DOC-1 MUST keep the sketch's geometry and constraints unchanged, and the new constraint MUST NOT be in the document, until a choice is made.
C5: A-UI-1 MUST mark the items involved in red and open the conflict card beside them.
C6: A-UI-1 MUST leave the view free to turn and zoom while the card is open, and treat Esc as Keep old.
C7: A-DOC-1 MUST save a sketch with a pending constraint without that constraint.
C8: A-SOLV-1 SHOULD have found the sentence, the rules and the first way out of a clash within 3 s, and within 0.2 s on average, for the clashes of the test sketches of 200 shapes; A-UI-1 shows the card with that way at once, and adds the other ways out when A-SOLV-1 has found them beside the window, which does not wait for them.
C9: A-UI-1 MUST hold the new constraint, and show it as a waiting row in the list of rules, until a choice is made.
V1: The document's hash is the same before the clash and while the card is open.
