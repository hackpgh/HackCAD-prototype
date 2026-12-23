---
id: R-LIB-007
title: Keep built-in, space and own libraries side by side
status: active
version: pending
rev: 1
page: REQ.LIB
slot: reqs
order: 7
requires: [R-LIB-001, R-LIB-002]
source: [F-LIB-3.C2, F-LIB-3.C6, F-LIB-3.AC5]
constrained_by: [A-LIB-1, A-PROF-1, A-FILE-1, A-UI-1]
design: [SCR-LIB-01.E8, SCR-LIB-01.S2, SCR-LIB-01.S4]
hash: 7dbdaca1fc6f
pins: [specification@0.20.18]
refs: [A-LIB-1]
---

C1: A-LIB-1 MUST read parts from the built-in library, one space library (a folder on a network drive) and the member's own library, and mark each part with its origin.
C2: A-LIB-1 MUST NOT change the built-in library.
C3: A-LIB-1 MUST write a part to a temporary name and then rename it, so that other computers never read a half-written file.
C4: A-LIB-1 MUST read the space library in the background with a limit of 5 s per attempt, and go on with the other libraries meanwhile.
C5: A-LIB-1 MUST keep a local copy of the files of the space library as last read, in the member's folder, and when the folder cannot be reached show its parts from that copy, with their pictures drawn from it, marked "offline".
C6: A-LIB-1 MUST NOT change a project when a library part gets a newer version, and MUST offer "Update to version <n>" in the menu of the part's row in the model tree; the update is one step of undo.
C7: A-LIB-1 MUST skip a faulty file, write its fault to the log, name it on the rail, and show all others.
V1: The space folder is removed while HackCAD runs.
