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
