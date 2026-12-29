---
id: R-ASM-001
title: Instances of one source
status: active
version: pending
rev: 1
page: REQ.ASM
slot: reqs
order: 1
source: [F-ASM-1.AC1, F-ASM-1.C1]
constrained_by: [A-ASM-1, A-DOC-1, A-FILE-1]
design: [SCR-ASM-01.E1, SCR-ASM-01.E2, SCR-ASM-01.S1, SCR-ASM-01.S3]
hash: 595b4e904917
pins: [specification@0.20.9]
refs: [A-ASM-1, A-DOC-1]
---

C1: A-ASM-1 MUST store an instance as a source reference (a part of the project, also one that came from the library, or a sub-assembly), a position and rotation, its insert mode and its name; its size is that of the part.
C2: A-ASM-1 MUST show a change to the source in all of its instances after the next rebuild, with their positions unchanged.
C3: A-ASM-1 MUST NOT copy geometry into the document for an instance.
C4: A-ASM-1 MUST keep an instance whose source cannot be found, with its position and joints.
C5: A-ASM-1 MUST report it as missing.
C6: A-DOC-1 MUST make inserting, moving, renaming and deleting instances undoable.
C7: A-DOC-1 MUST remove the joints of a deleted instance in the same step.
V1: Editing one side plate changes both plates of the gantry.
