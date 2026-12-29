---
id: R-CAM-001
title: Job, setup and operation records
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 1
source: [F-CAM-1.C1, F-CAM-1.C2]
constrained_by: [A-CAM-1, A-DOC-1, A-FILE-1]
design: [SCR-CAM-01.E1, SCR-CAM-01.E2, SCR-CAM-01.E3, SCR-CAM-01.S1, DLG-CAM-01.E8]
hash: 25547845e2b3
pins: [specification@0.20.9]
---

C1: A-CAM-1 MUST store a job with a name, a machine profile reference, one stock, one work zero and at least one setup, and a setup with a side, a flip (none, X or Y), registration pins and an ordered list of operations.
C2: A-CAM-1 MUST store each operation with its type, its geometry references, its tool, its depth, side, stepover, depth per pass and tabs, and an on/off state.
C3: A-DOC-1 MUST make every change to a job, a setup or an operation an undoable command.
C4: A-FILE-1 MUST save and reopen a job with every field unchanged.
C5: A-FILE-1 MUST NOT save toolpaths or simulation results as part of the document's intent.
C6: A-CAM-1 MUST keep a job whose machine profile cannot be found, mark it "machine missing", and refuse to simulate or post it.
C7: A-UI-1 MUST show the job's machine, blank size and fit in one line.
C8: A-UI-1 MUST keep tools that need a job unavailable, with the reason on hover and focus, until one exists.
V1: A job survives save, reopen and undo without a difference, and a missing machine never turns into another machine.
<!-- file: TC-1.md -->
---
id: TC-1
title: A two-setup job round-trips
verifies: [C1, C2, C4, C5]
---

**Runner.** GoogleTest (core)

**Given** a job "router-top" on "Shapeoko 3 XL" with setups A (no flip) and B (flip X), and 3 and 2 operations.

**When** the project is saved and reopened.

**Then** both documents are equal field by field, in the same operation order, and the saved file holds no toolpath points.
<!-- file: TC-2.md -->
---
id: TC-2
title: Edits can be undone
verifies: [C3]
---

**Runner.** GoogleTest (core)

**Given** the job from TC-1.

**When** an operation's depth is changed from 9.525 to 6 mm, an operation is moved, and setup B is deleted, then undo is run three times.

**Then** the job equals the original.
<!-- file: TC-3.md -->
---
id: TC-3
title: A missing machine is not replaced
verifies: [C6]
---

**Runner.** GoogleTest (core)

**Given** a project whose job refers to a machine profile "Old mill" that no library holds.

**When** the project is opened and simulation and posting are requested.

**Then** the job is kept and marked "machine missing", both requests are refused with that reason, and the reference still reads "Old mill".
<!-- file: TC-4.md -->
---
id: TC-4
title: Before and after a job exists
verifies: [C7, C8]
---

**Runner.** Qt Test (shell)

**Given** a project without a job, with the CAM tab open.

**When** Simulate is focused, and then the router table job is created.

**Then** Simulate is unavailable with "create a job first", and then the line reads "Shapeoko 3 XL · 21 × 15 in · fits" and Add setup is available.
<!-- file: prose.md -->
**Requirement.** A CNC job is stored in the project as plain data: a machine, a blank, a zero and an ordered list of setups, each with its operations. Toolpaths and simulations are worked out from it and are never the source of truth.

- The toolpath engine must store a job with a name, a machine profile reference, one stock, one work zero and at least one setup, and a setup with a side, a flip (none, X or Y), registration pins and an ordered list of operations.
- The toolpath engine must store each operation with its type, its geometry references, its tool, its depth, side, stepover, depth per pass and tabs, and an on/off state.
- The document store must make every change to a job, a setup or an operation an undoable command.
- The project file must save and reopen a job with every field unchanged, and must not save toolpaths or simulation results as part of the document's intent.
- The toolpath engine must keep a job whose machine profile cannot be found, mark it "machine missing", and refuse to simulate or post it.
- The app window must show the job's machine, blank size and fit in one line, and must keep tools that need a job unavailable, with the reason on hover and focus, until one exists.

**Rationale.** Storing intent only, as for the rest of the document (SRC-15#p46), means old toolpaths can never be mistaken for current ones. Replacing a missing machine silently would apply the wrong travel and limits.

**Verification.** GoogleTest round-trips a two-setup job and undoes each kind of edit. A negative test opens a project whose machine profile has been removed. A job survives save, reopen and undo without a difference, and a missing machine never turns into another machine.
