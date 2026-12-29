---
id: R-CAM-001
title: Job, setup and operation records
status: active
version: pending
rev: 2
page: REQ.CAM
slot: reqs
order: 1
source: [F-CAM-1.C1, F-CAM-1.C2]
constrained_by: [A-CAM-1, A-DOC-1, A-FILE-1]
design: [SCR-CAM-01.E1, SCR-CAM-01.E2, SCR-CAM-01.E3, SCR-CAM-01.S1, DLG-CAM-01.E8]
hash: 398321bd3725
pins: [specification@0.20.9]
refs: [A-CAM-1, A-DOC-1, A-FILE-1, A-UI-1]
---

C1: A-CAM-1 MUST store a job with a name, a machine profile reference (its ID and its name), the body that is cut, one stock, one work zero and at least one setup, and a setup with a side, a flip (none, X or Y), registration pins with their diameter, and an ordered list of operations.
C2: A-CAM-1 MUST store each operation with its type, its geometry references, its tool, its depth, side, stepover, depth per pass, tabs, and the feeds and spindle speed that the user changed, and an on/off state.
C3: A-DOC-1 MUST make every change to a job, a setup or an operation an undoable command.
C4: A-FILE-1 MUST save and reopen a job with every field unchanged.
C5: A-FILE-1 MUST NOT save toolpaths or simulation results as part of the document's intent, nor whether a machine is ready or a blank fits.
C6: A-CAM-1 MUST keep a job whose machine profile cannot be found, mark it "machine missing", and refuse to simulate or post it.
C7: A-UI-1 MUST show the job's machine, blank size and fit in one line.
C8: A-UI-1 MUST keep tools that need a job unavailable, with the reason on hover and focus, until one exists.
C9: A-CAM-1 MUST refuse to delete the last setup of a job.
C10: A-CAM-1 MUST store with a job the material when a member chose one, and each bit that its operations use, once, with its number and a copy of its data, so that the job knows its bits without the library.
V1: A job survives save, reopen and undo without a difference, and a missing machine never turns into another machine.
