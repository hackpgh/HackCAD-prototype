---
id: R-SKT-025
title: Rules that are already implied are dropped
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 25
source: [F-SKT-5.C4, F-SKT-5.AC3]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-023]
design: [UXR-SKETCH-003.C1, UXR-SKETCH-003.C2, FL-SKETCH-02]
hash: 37ab17b91504
pins: [specification@0.10.1]
---

C1: A-SOLV-1 MUST detect a new geometric constraint that the existing ones already imply.
C2: A-DOC-1 MUST NOT add an implied geometric constraint.
C3: A-UI-1 MUST show a note in the hint bar for at least 4 seconds that names the rule, such as "Already horizontal, so this rule wasn't added".
C4: A-DOC-1 MUST add an implied dimension as a reference, so that its value is shown without being enforced.
C5: A-DOC-1 MUST NOT record an undo step for a constraint that was not added.
V1: The constraint count and the undo stack are unchanged after an implied rule.
<!-- file: TC-1.md -->
---
id: TC-1
title: Horizontal twice
verifies: [C1, C2, C3, C5]
---

Framework: Qt Test.

**Given** a horizontal line and an undo stack with three entries.

**When** Shift+H is pressed with the line selected.

**Then** the constraint count and the undo stack are unchanged, and the hint bar shows "Already horizontal, so this rule wasn't added" for at least 4 seconds.
<!-- file: TC-2.md -->
---
id: TC-2
title: Implied through others
verifies: [C1]
---

Framework: GoogleTest.

**Given** line A parallel to line B, and B perpendicular to C.

**When** perpendicular is added between A and C.

**Then** it is reported as implied and not added.
<!-- file: TC-3.md -->
---
id: TC-3
title: An implied size
verifies: [C4]
---

Framework: GoogleTest.

**Given** a side profile 6 in deep and 1 1/2 in high at the front, with a 30° top line, fully defined.

**When** the rear height is dimensioned.

**Then** it is a reference that reads (4.96) in inches.
<!-- file: prose.md -->
**Requirement.** A rule that is already true because of the others, such as a second horizontal rule on a level line, is not added. A note in the hint bar says so for at least 4 seconds (an assumed time): "Already horizontal, so this rule wasn't added". There is nothing to undo, because nothing changed.

A size that the others already fix is kept as a reference in grey brackets, because the member evidently wants to see it.

**Rationale.** Redundant rules are harmless until a later edit, when they turn into baffling clashes. SRC-23 step 7 shows the case of the implied size: the rear height (4.96).

**Verification.** The constraint count and the undo stack are unchanged after an implied rule.

- TC-1 (Qt Test): Horizontal twice.
- TC-2 (GoogleTest): Implied through others.
- TC-3 (GoogleTest): An implied size.
