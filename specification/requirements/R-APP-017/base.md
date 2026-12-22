---
id: R-APP-017
title: Error coach
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 17
source: [F-APP-4.AC2, F-APP-4.AC3, F-APP-4.C2, F-APP-2.C5, SRC-16#p6, SRC-16#p11, SRC-16#p14]
constrained_by: [A-HELP-1, A-EVAL-1, A-UI-1]
design: [SCR-HELP-03, FL-HELP-03, UXR-HELP-002]
requires: [R-APP-016]
hash: 62f521920339
pins: [specification@0.19.16]
---

C1: A-HELP-1 MUST turn every feature failure into: what failed, why in plain words with the measured values, and two ways on.
C2: A-HELP-1 MUST offer as the first fix, when the failure depends on a size, the largest value that builds, found by trying it in the evaluator and rounded down to a tidy value (0.5 mm or 1/32 in).
C3: A-HELP-1 MUST find that value within 1 s, and otherwise offer a different helpful action.
C4: A-UI-1 MUST open the coach on the failed feature without a modal dialog, and the rest of the model MUST stay usable.
C5: A-UI-1 MUST apply a fix as one undoable step.
C6: A-UI-1 MUST show the first failed feature when several fail, with the number of later ones.
C7: A-HELP-1 MUST give a general explanation, with "Edit" and "Suppress", for a failure it does not recognise, and keep the technical text under "Details".
V1: For each known failure, the offered value builds when applied.
<!-- file: TC-1.md -->
---
id: TC-1
title: The suggested value works
verifies: [C1, C2, C3]
---

GoogleTest, core.

**Given** a 20 × 20 × 3 mm plate whose four top edges have a 4 mm fillet, and a 10 mm cube with a shell of 6 mm wall.
**When** the coach's message is requested for each, and its first fix is applied.
**Then** each message names the feature and contains the measured 3 mm and 10 mm; the suggestion is a multiple of 0.5 mm below the failing value; the feature builds with it and fails with 0.5 mm more; and each answer arrives within 1 s.
<!-- file: TC-2.md -->
---
id: TC-2
title: Usable and undoable
verifies: [C4, C5]
---

Qt Test, shell.

**Given** the plate from TC-1 showing the coach.
**When** the viewport is orbited, another body is renamed, the first fix is clicked, and Undo is pressed.
**Then** orbiting and renaming work while the card is open; the fix closes the card and the timeline is no longer red; after one Undo the fillet is red at 4 mm again.
<!-- file: TC-3.md -->
---
id: TC-3
title: Several failures and unknown ones
verifies: [C6, C7]
---

Qt Test, shell, with a test feature that fails with the text "BRep_API: command not done".

**Given** a history where the test feature fails and two later features depend on it.
**When** the coach opens.
**Then** it explains the test feature and says "2 more after it"; it offers "Edit" and "Suppress"; and the technical text shows only after "Details" is clicked.
<!-- file: prose.md -->
**Requirement.** When a feature cannot be built, the error coach says what failed, why, with the measured sizes, and offers two ways on. For example: "Fillet too large for this edge. The edge is 3 mm long and the radius is 2 mm. Try 1.5 mm · Edit fillet". If a size is the problem, the first button carries the largest value that works. That value is found by actually trying it and is rounded down to a tidy 0.5 mm or 1/32 in (rounding assumed). If none is found within 1 second, another helpful action is offered, such as a chamfer. The coach never blocks the window, and the rest of the model stays usable. A fix is one step that can be undone. When several features fail, the first is explained and the later ones are counted. Unknown failures get a general explanation with Edit and Suppress, and the technical text is under Details.

**Rationale.** A refused operation without a reason is why members gave up on other programs (SRC-15#p38). A suggested value that fails too would be worse than none.

**Verification.** GoogleTest on real failing models; Qt Test of the card.
