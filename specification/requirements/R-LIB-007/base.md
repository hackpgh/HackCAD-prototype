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
pins: [specification@0.20.18]
---

C1: A-LIB-1 MUST read parts from the built-in library, one space library (a folder on a network drive) and the member's own library, and mark each part with its origin.
C2: A-LIB-1 MUST NOT change the built-in library.
C3: A-LIB-1 MUST write a part to a temporary name and then rename it, so that other computers never read a half-written file.
C4: A-LIB-1 MUST read the space library in the background with a limit of 5 s per attempt, and go on with the other libraries meanwhile.
C5: A-LIB-1 MUST keep a local copy of the last read list and pictures of the space library, and show them marked "offline" when the folder cannot be reached.
C6: A-LIB-1 MUST NOT change a project when a library part gets a new version, and MUST offer "Update to version <n>" for it.
C7: A-LIB-1 MUST skip a faulty file, write its fault to the log, and show all others.
V1: The space folder is removed while HackCAD runs.
<!-- file: TC-1.md -->
---
id: TC-1
title: Three origins
verifies: [C1, C2, C7]
---

GoogleTest.

**Given** a temporary space folder with three parts, one of them faulty, and an own library with one.

**When** the libraries are read and a write to a built-in part is tried.

**Then** the two sound space parts, the own one and all built-in ones are listed with their origin; the fault is in the log; the write is refused.
<!-- file: TC-2.md -->
---
id: TC-2
title: Drive gone
verifies: [C4, C5]
---

Qt Test.

**Given** a space folder that was read once and now does not answer.

**When** HackCAD is started and a project that uses two space parts is opened.

**Then** the window is usable at once; after 5 s the grey offline line appears; the shelf shows the last list; the project is complete.
<!-- file: TC-3.md -->
---
id: TC-3
title: Write safely and update
verifies: [C3, C6]
---

GoogleTest.

**Given** a project with version 1 of a space part, and a second process that reads the folder in a loop.

**When** version 2 is written 100 times in a row.

**Then** the reader never sees a broken file; the project still has version 1 and lists an available update; after accepting it has version 2 in one undo step.
<!-- file: prose.md -->
**Requirement.** Parts come from three places: the built-in library, which nobody can change; the space's library, a folder on the shared network drive; and the member's own. Chips show and filter the origin. The network folder is read in the background; if it does not answer within 5 seconds (assumed), HackCAD goes on without it, shows the last known list as offline, and offers Retry. Projects keep working, because they hold copies of the parts they use. If a part on the shelf gets a new version, projects do not change by themselves; the member is offered the update. One faulty file does not hide the others. Files are written so that nobody can read a half-finished one.

**Rationale.** The space needs no server and no accounts, only a folder (SRC-15#p51). Network drives fail, and a class must not stop because of it.

**Verification.** A folder that disappears, answers slowly, and is written by two computers.
