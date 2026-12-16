---
id: R-SKT-024
title: Three ways out of a clash
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 24
source: [F-SKT-5.C2, F-SKT-5.AC2, F-SKT-5.AC4]
constrained_by: [A-DOC-1, A-UI-1]
requires: [R-SKT-023]
design: [DLG-SKETCH-03.E3, DLG-SKETCH-03.E4, DLG-SKETCH-03.E5, DLG-SKETCH-03.S2, DLG-SKETCH-03.I1, DLG-SKETCH-03.I3]
hash: 931ba74f7223
pins: [specification@0.10.1]
---

C1: A-UI-1 MUST offer Keep new, Keep old and, for a dimension, Make it a reference, each naming its result.
C2: A-DOC-1 MUST on Keep new remove one constraint of the clashing set and add the new one, and name the one it removes on the button.
C3: A-UI-1 MUST propose the most recently added constraint of the set for removal, and let the member pick another one of the set.
C4: A-DOC-1 MUST on Keep old discard the new constraint, or restore the former value of a changed one.
C5: A-DOC-1 MUST on Make it a reference keep the new dimension as a reference that shows the measured value in brackets and is not enforced.
C6: A-UI-1 MUST preview the resulting geometry as a ghost while a choice is hovered.
C7: A-DOC-1 MUST record the choice as one undo step that returns to the sketch as it was before the new constraint was added.
V1: Each choice is applied to the same clash, and the constraints and geometry are compared.
<!-- file: TC-1.md -->
---
id: TC-1
title: Keep new
verifies: [C1, C2, C3]
---

Framework: GoogleTest.

**Given** the two halves of 30, the right one added last, and a pending width of 50.

**When** Keep new is chosen; then, from the start, Keep new with the left half picked.

**Then** the first time the right half's dimension is gone and the width is 50 with a left half of 30; the second time the left half's dimension is gone and the right half is 30. The first button read "Keep 50 · removes: right half is 30".
<!-- file: TC-2.md -->
---
id: TC-2
title: Keep old
verifies: [C4]
---

Framework: GoogleTest.

**Given** a defined sketch whose width of 60 is changed to 50, which clashes.

**When** Keep old is chosen.

**Then** the width is 60, and no constraint was added or removed.
<!-- file: TC-3.md -->
---
id: TC-3
title: Make it a reference
verifies: [C5]
---

Framework: GoogleTest.

**Given** the two halves and the pending width of 50.

**When** Make it a reference is chosen, and then the left half is changed to 35.

**Then** the width shows (60) and then (65), and it removes no freedom.
<!-- file: TC-4.md -->
---
id: TC-4
title: Preview and undo
verifies: [C6, C7]
---

Framework: Qt Test.

**Given** the open card.

**When** Keep new is hovered, then clicked, and undo is pressed once.

**Then** a ghost 50 wide is shown while hovering; after the undo the sketch has both halves at 30, no width and no card.
<!-- file: TC-5.md -->
---
id: TC-5
title: No reference for a rule without a number
verifies: [C1]
---

Framework: Qt Test.

**Given** a clash made by a horizontal rule.

**When** the card is read.

**Then** it has Keep new and Keep old, and no third button.
<!-- file: prose.md -->
**Requirement.** The card offers up to three ways out, and each button says what it does:

- **Keep new** adds the new value and removes one clashing rule, which is named: "Keep 50 · removes: right half is 30". The most recent rule is proposed, and another can be picked.
- **Keep old** drops the new value, or puts the former one back.
- **Make it a reference** keeps the number on show in grey brackets, such as (60), but enforces nothing. It is offered for sizes only.

Hovering a button previews the result. The choice is one undo step, back to the sketch before the clash.

**Rationale.** The three choices are SRC-15's. Naming the rule that will be removed matters most, because a rule that vanishes unseen is the very problem the card exists to solve.

**Verification.** Each choice is applied to the same clash, and the constraints and geometry are compared.

- TC-1 (GoogleTest): Keep new.
- TC-2 (GoogleTest): Keep old.
- TC-3 (GoogleTest): Make it a reference.
- TC-4 (Qt Test): Preview and undo.
- TC-5 (Qt Test): No reference for a rule without a number.
