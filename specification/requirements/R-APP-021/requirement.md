---
id: R-APP-021
title: Tutorial engine
status: active
version: pending
rev: 1
page: REQ.APP
slot: reqs
order: 21
source: [F-APP-4.AC4, F-APP-4.C5, SRC-16#p11, SRC-15#p18]
constrained_by: [A-HELP-1, A-UI-1]
design: [SCR-HELP-04, FL-HELP-02, UC-HELP-02]
requires: [R-APP-016]
hash: 65e119f163b0
pins: [specification@0.21.4]
refs: [A-HELP-1, A-UI-1]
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
