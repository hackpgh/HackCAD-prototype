---
id: R-HIST-008
title: Show the history and roll it back
status: active
version: pending
rev: 1
page: REQ.HIST
slot: reqs
order: 8
requires: [R-HIST-002, R-HIST-003]
source: [F-HIST-1.AC1, F-HIST-1.AC2, F-HIST-1.AC3, F-HIST-1.AC7]
constrained_by: [A-UI-1, A-DOC-1, A-EVAL-1, M-PART-1, A-SOLV-1]
design: [SCR-MODEL-02.E1, SCR-MODEL-02.E3, SCR-MODEL-02.E5, SCR-MODEL-02.S1, SCR-MODEL-02.S2, SCR-MODEL-02.S8, SCR-MODEL-02.I1, SCR-MODEL-02.I3, SCR-MODEL-02.A1]
hash: 881647fc7aff
pins: [specification@0.21.4]
refs: [A-DOC-1, A-EVAL-1, A-SOLV-1, A-UI-1]
---

C1: A-UI-1 MUST list the steps of the active part from left to right in build order, each with its tool icon, name and key value.
C2: A-DOC-1 MUST name a new step with its tool name and the next number never used for that tool in the part, and allow any other name.
C3: A-DOC-1 MUST store the position of the rollback bar in the part and change it by a command that can be undone.
C4: A-EVAL-1 MUST evaluate only the steps before the rollback bar, and take them from the cache when they are there.
C5: A-DOC-1 MUST insert a step made while rolled back at the bar, and move the bar behind it.
C6: A-UI-1 MUST roll back to a step on a click, open it for editing on a double-click, and return to the end with Roll to end.
C7: A-UI-1 MUST show a blue dot on a sketch that is not fully defined and on the first step that uses it, as reported by A-SOLV-1.
C8: A-UI-1 MUST offer rollback, editing and suppressing from the keyboard.
C9: A-UI-1 MUST leave the rollback bar where it was before the double-click when a step before it is opened.
C10: A-UI-1 MUST put the keyboard in the first field of a step that is opened, and of a tool once what it works on is picked, unless another field is being typed in.
V1: A scripted session builds three steps, rolls back, inserts a fourth and returns to the end.
