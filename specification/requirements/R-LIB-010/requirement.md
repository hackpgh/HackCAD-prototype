---
id: R-LIB-010
title: Show the owner, take suggestions, and ship the Gridfinity sizes
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 10
requires: [R-LIB-008, R-LIB-009]
source: [F-LIB-3.AC6, F-LIB-3.C4, F-LIB-3.C5]
constrained_by: [A-LIB-1, A-PRM-1, A-UI-1]
design: [SCR-LIB-01.E6, DLG-LIB-04.E5]
hash: 0cab6fc1c111
pins: [specification@0.10.28]
---

C1: A-UI-1 MUST show "Shared by <owner>" and Suggest change on every part of the space library.
C2: A-LIB-1 MUST store a suggestion (text, author, date and an optional changed copy of at most 20 MB) beside the part without changing the part.
C3: A-UI-1 MUST show the owner the number of open suggestions, open the changed copy with Take over, and close a suggestion with a reply.
C4: A-PRM-1 MUST offer the parameter set "Gridfinity" with grid = 42 mm, unit_h = 7 mm, r_cell = 4 mm and base_h = 5 mm, and add it to a project in one undo step.
C5: A-PRM-1 MUST keep existing parameters of the same name when a set is added, and list them.
V1: A suggestion is sent, taken over and published as a new version.
