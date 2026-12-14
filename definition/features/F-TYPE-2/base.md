---
id: F-TYPE-2
title: Type profiles as data files
status: active
version: 0.2.0
rev: 0
page: FEAT.TYPE
slot: features
order: 2
source: [SRC-15#p5, SRC-15#p6, SRC-15#p19, SRC-15#p45]
requires: [F-APP-1]
design: none — a profile is a file with no screen of its own; members see its effect through F-TYPE-1 and F-TYPE-3
hash: b0cafc3d3c99
---

G1: A makerspace can fit the project types to its own shop without a programmer.
C1: Each project type is described by a data file: start templates, tools, units, library shelves, drawing template and export choices (PT-3). Should.
C2: A space can replace or adjust a type by placing its own file in a shared folder (PT-3). Should.
C3: A faulty file never stops the app; the built-in type is used and the fault is reported. Must.
AC1: With a space file that moves the Hardware shelf first for Woodworking, new woodworking projects on every lab computer open with Hardware first (UC-1).
AC2: With an unreadable space file, the app starts, uses the built-in type, and names the file and the fault (UC-1).
AC3: A project made with a customised type opens correctly on a computer without that customisation (UC-1).
<!-- file: prose.md -->
**Problem.** Every makerspace stocks different materials and owns different machines. If the project types were fixed in the program, only a developer could adapt them.

**Change.** Each project type is a data file listing its start templates, tools, units, library shelves, drawing template and export choices. A space can put its own version in a shared folder to replace a type or change parts of it. A file that cannot be read never stops the app: the built-in type is used, and the message names the file and the fault. Projects do not depend on the customisation, so they open anywhere.

There is no editing screen for profiles. Members see their effect when they create a project.

**Done when.** A space file that puts Hardware first takes effect on every lab computer; a broken file is reported and ignored; and projects made with a customised type open on a computer without it.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Fit a project type to our shop
---

**Actor:** Space admin. **Precondition:** The admin can write to the space's shared folder.

**Goal:** Make new projects start with the shelves and units this shop uses.

**Outcome:** New projects on every lab computer follow the space's file; existing projects are unchanged.
