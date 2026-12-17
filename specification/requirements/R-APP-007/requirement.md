---
id: R-APP-007
title: Autosave
status: active
version: 0.10.28
rev: 4
page: REQ.APP
slot: reqs
order: 7
source: [F-APP-2.C3, F-APP-2.AC4, SRC-15#p57]
constrained_by: [A-DOC-1, A-FILE-1, A-UI-1]
design: [SCR-SHELL-04.S1, SCR-SHELL-04.S2]
requires: [R-APP-005]
hash: 4e91b7194649
refs: [A-DOC-1, A-UI-1]
pins: [specification@0.10.15]
---

C1: A-DOC-1 MUST write a recovery copy of every open document that has unsaved changes, 60 s after the first change since the last copy, and repeat this while changes continue; after a failure it tries again 60 s later.
C2: A-DOC-1 MUST write recovery copies to the member's local application data folder and MUST NOT write to the project file.
C3: A-DOC-1 MUST write recovery copies on a background thread and MUST NOT hold up a command for more than 5 ms to do so.
C4: A-DOC-1 MUST delete a document's recovery copy and journal after a successful save and after a normal close.
C5: A-UI-1 MUST show in the status bar the time of the last recovery copy, and an amber warning with the reason when one cannot be written.
V1: After 60 s of changes a recovery copy exists and the project file is untouched.
