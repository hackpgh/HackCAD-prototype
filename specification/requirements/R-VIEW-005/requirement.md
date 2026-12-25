---
id: R-VIEW-005
title: Status block
status: active
version: pending
rev: 1
page: REQ.VIEW
slot: reqs
order: 5
source: [F-VIEW-5.AC1, F-VIEW-5.AC2, F-VIEW-5.AC3, F-VIEW-5.C1, F-VIEW-5.C2, F-VIEW-5.C3, SRC-15#p33, SRC-16#p7, SRC-28#p20]
constrained_by: [A-UI-1]
design: [SCR-SHELL-08, UXR-SHELL-007, FL-SHELL-05]
requires: [R-VIEW-001, R-TYPE-009]
hash: 041c27d35d89
pins: [specification@0.12.6]
refs: [A-UI-1]
---

C1: A-UI-1 MUST show a pill in the viewport's lower-right corner with one count per kind of item reported, such as "2 REF · 2 free", leaving out counts of zero.
C2: A-UI-1 MUST NOT show the block when there is nothing to report.
C3: A-UI-1 MUST expand or collapse it with a click on the pill and with B, and collapse it when the pointer leaves it or the active tool changes.
C4: A-UI-1 MUST list, when expanded, each reference with its source and linked state and the actions show or hide, "Copy into sketch" and remove; the free parts; and whether parts are see-through.
C5: A-UI-1 MUST keep hiding separate from removing: a hidden reference stays in the list and in the count.
C6: A-UI-1 MUST open a project with the block in the state, expanded or collapsed, that the member last chose with a click or B.
C7: A-UI-1 MUST let other parts of the app register a count and a list section.
V1: Two references and two free parts read "2 REF · 2 free".
