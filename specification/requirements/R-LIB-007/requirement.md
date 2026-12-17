---
id: R-LIB-007
title: Keep built-in, space and own libraries side by side
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 7
requires: [R-LIB-001, R-LIB-002]
source: [F-LIB-3.C2, F-LIB-3.C6, F-LIB-3.AC5]
constrained_by: [A-LIB-1, A-PROF-1, A-FILE-1, A-UI-1]
design: [SCR-LIB-01.E8, SCR-LIB-01.S2, SCR-LIB-01.S4]
hash: 451f1ee6d874
pins: [specification@0.10.28]
---

C1: A-LIB-1 MUST read parts from the built-in library, one space library (a folder on a network drive) and the member's own library, and mark each part with its origin.
C2: A-LIB-1 MUST NOT change the built-in library.
C3: A-LIB-1 MUST write a part to a temporary name and then rename it, so that other computers never read a half-written file.
C4: A-LIB-1 MUST read the space library in the background with a limit of 5 s per attempt, and go on with the other libraries meanwhile.
C5: A-LIB-1 MUST keep a local copy of the last read list and pictures of the space library, and show them marked "offline" when the folder cannot be reached.
C6: A-LIB-1 MUST NOT change a project when a library part gets a new version, and MUST offer "Update to version <n>" for it.
C7: A-LIB-1 MUST skip a faulty file, write its fault to the log, and show all others.
V1: The space folder is removed while HackCAD runs.
