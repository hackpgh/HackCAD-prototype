---
id: R-APP-021
title: Tutorial engine
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 21
source: [F-APP-4.AC4, F-APP-4.C5, SRC-16#p11, SRC-15#p18]
constrained_by: [A-HELP-1, A-UI-1]
design: [SCR-HELP-04, FL-HELP-02, UC-HELP-02]
requires: [R-APP-016]
hash: 3e56767d51d0
pins: [specification@0.21.4]
---

C1: A-HELP-1 MUST run a tutorial from a data file that gives, for each step, the text, the reason, the control to point at, and the condition on the document that makes it done.
C2: A-HELP-1 MUST mark a step as done when its condition holds, however the member got there, and unmark it when an undo makes it false.
C3: A-UI-1 MUST ring the step's control, and first show the panel or tab it is on when it is hidden.
C4: A-UI-1 MUST NOT disable any tool during a tutorial.
C5: A-HELP-1 MUST offer to undo to the last done step when a change made outside the step keeps its condition from being met.
C6: A-HELP-1 MUST do the step for the member on "Skip step", with the same result as the script for that step.
C7: A-HELP-1 MUST keep the progress of a tutorial that is left, and continue at the same step later.
C8: A-HELP-1 MUST refuse a tutorial file with a missing control or an unknown condition, with the step's number.
V1: Skipping every step of each tutorial gives the same model as doing them.
<!-- file: TC-1.md -->
---
id: TC-1
title: Done means done
verifies: [C1, C2]
---

GoogleTest with a three-step test tutorial: sketch a 40 × 40 rectangle; extrude it 10 mm; fillet one edge 2 mm.

**Given** the tutorial at step 1.
**When** the rectangle is made by typing its size, the extrude by a command, and the extrude is then undone and redone.
**Then** steps 1 and 2 are done; step 2 becomes open after the undo and done after the redo; step 3 is the current one.
<!-- file: TC-2.md -->
---
id: TC-2
title: Pointing without locking
verifies: [C3, C4, C5]
---

Qt Test, shell.

**Given** the test tutorial at step 2, with the properties panel collapsed and the Drawing tab open.
**When** the step is shown; then the member deletes the sketch.
**Then** the Model tab opens, the Extrude button has the ring, all other tools are enabled, and after the deletion "Undo to the last step" is offered and restores the sketch.
<!-- file: TC-3.md -->
---
id: TC-3
title: Skip, leave and continue
verifies: [C6, C7]
---

Qt Test, shell.

**Given** the test tutorial.
**When** all three steps are skipped in one run and done by hand in another; and in a third run the member leaves at step 2, restarts the app and clicks "Continue".
**Then** the first two models are equal in volume and feature list; the third run continues at step 2 with the rectangle present.
<!-- file: TC-4.md -->
---
id: TC-4
title: Faulty files
verifies: [C8]
---

GoogleTest.

**Given** tutorial files whose step 2 points at the control `no_such_button`, or uses the condition `foo`.
**When** each is loaded.
**Then** both are refused with a message containing "step 2" and the faulty name.
<!-- file: prose.md -->
**Requirement.** A tutorial is a data file. Each step has its text, a reason, the control to point at, and a condition on the model that decides when it is done. A step is ticked when the condition holds, no matter which way the member got there, and unticked if an undo makes it false. The control is ringed in the real window, and a hidden panel or tab is opened first. No tool is locked. If the member has done something that prevents the step, the app offers to undo to the last finished step. "Skip step" does the step for them. A tutorial that is left can be continued at the same step. A faulty tutorial file is refused with the number of the faulty step.

**Rationale.** Checking the model, not the clicks, means the member has really done it (AC4) and can explore on the way.

**Verification.** GoogleTest on the engine; Qt Test that plays a tutorial.
