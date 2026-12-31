---
id: R-HIST-013
title: Say which step is being edited and offer the way back
status: active
version: pending
rev: 1
page: REQ.HIST
slot: reqs
order: 13
requires: [R-HIST-008]
source: [F-HIST-4.AC1]
constrained_by: [A-UI-1, A-DOC-1]
design: [SCR-MODEL-04.E1, SCR-MODEL-04.E2, SCR-MODEL-04.S1, SCR-MODEL-04.I1, SCR-MODEL-04.I2, SCR-MODEL-04.A1, SCR-MODEL-02.S6]
hash: 6be8fe004c0d
pins: [specification@0.21.4]
refs: [A-DOC-1, A-UI-1]
---

C1: A-UI-1 MUST show the amber banner "Editing step N of M · <name>" above the viewport while any step but the last is open, where M counts all steps of the part.
C2: A-UI-1 MUST mark the same step in amber in the History bar.
C3: A-UI-1 MUST offer Back to latest in the banner, which commits valid changes, closes the step and returns to the end of the history, also when the bar stood before it.
C4: A-UI-1 MUST ask "Keep the changes to <name>?" with Keep, Discard and Cancel when Back to latest is used while the open step cannot be built.
C5: A-UI-1 MUST NOT show the banner when the last step is edited.
C6: A-DOC-1 MUST join all changes made in one opening of a step's panel into one undo step.
V1: The banner text is compared for each step of a nine-step part.
