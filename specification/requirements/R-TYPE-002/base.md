---
id: R-TYPE-002
title: Space profiles override built-in ones
status: active
version: 0.2.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 2
source: [F-TYPE-2.AC1, F-TYPE-2.AC2, F-TYPE-2.AC3, F-TYPE-2.C2, F-TYPE-2.C3, SRC-15#p19]
constrained_by: [A-PROF-1]
design: [DLG-SHELL-03.E4]
requires: [R-TYPE-001]
hash: dc3aaca8b66f
---

C1: A-PROF-1 MUST read profiles from the built-in set and then from `profiles/` in the configured space folder, where a file with the same ID replaces only the keys it contains.
C2: A-PROF-1 MUST add a file with a new ID as an extra project type.
C3: A-PROF-1 MUST check each file against the profile schema, ignore a faulty one completely, and report the file name, the key and the reason.
C4: A-PROF-1 MUST use the built-in profiles when the space folder cannot be reached within 2 s.
C5: A-PROF-1 MUST store the type ID in the project, and open a project whose type ID is unknown as the built-in type it was based on.
C6: A-PROF-1 MUST treat profiles as data only and never run or load code from them.
V1: A space file that only reorders shelves changes nothing else.
<!-- file: TC-1.md -->
---
id: TC-1
title: Partial override and a new type
verifies: [C1, C2]
---

GoogleTest, core.

**Given** a space folder with `woodworking.json` holding only the ID and the shelves Hardware, Lumber, Sheet goods; and `jewelry.json` with the ID `jewelry`, based on `print3d`.
**When** the profiles are loaded.
**Then** woodworking has the new shelf order and otherwise equals the built-in one; there are five types; and `jewelry` has millimetres.
<!-- file: TC-2.md -->
---
id: TC-2
title: Faulty files and a missing folder
verifies: [C3, C4, C6]
---

GoogleTest, core.

**Given** `machining.json` with the units `"furlongs"`, `woodworking.json` cut off half-way, `x.json` with a `script` key, and, in a second run, a folder that does not answer.
**When** the profiles are loaded.
**Then** all built-in types are unchanged; three reports name the file, with `units` and `script` named for the first and last; and the second run returns the built-in types within 2.5 s.
<!-- file: TC-3.md -->
---
id: TC-3
title: A project travels
verifies: [C5]
---

GoogleTest, core.

**Given** a project made as `jewelry`.
**When** it is opened without the space folder, saved, and opened with the folder again.
**Then** it opens as 3D print with one notice, its model is unchanged, and at the end it is `jewelry` again.
<!-- file: prose.md -->
**Requirement.** Profiles are read from the app and then from the folder `profiles/` in the space's shared folder. A space file with the same ID replaces only the keys it contains, so a file that reorders the shelves changes nothing else. A file with a new ID adds a project type. Every file is checked. A faulty one is ignored as a whole, and the app names the file, the key and the reason. If the shared folder does not answer within 2 seconds (assumed), the built-in types are used. A project remembers its type and the built-in type that one was based on, so it opens on a computer without the space's files. Profiles are data and cannot run code.

**Rationale.** A space can adapt HackCAD to its shop (PT-3), and a typing mistake on the shared drive must not stop every lab computer.

**Verification.** GoogleTest with temporary folders.
