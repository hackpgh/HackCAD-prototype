---
id: R-ASM-001
title: Instances of one source
status: active
version: 0.2.0
rev: 0
page: REQ.ASM
slot: reqs
order: 1
source: [F-ASM-1.AC1, F-ASM-1.C1]
constrained_by: [A-ASM-1, A-DOC-1, A-FILE-1]
design: [SCR-ASM-01.E1, SCR-ASM-01.E2, SCR-ASM-01.S1, SCR-ASM-01.S3]
hash: 03b4e9038da2
pins: [specification@0.20.9]
---

C1: A-ASM-1 MUST store an instance as a source reference (part, library component, board, linked file or sub-assembly), a position and rotation, a size choice where the source has one, its insert mode and its name.
C2: A-ASM-1 MUST show a change to the source in all of its instances after the next rebuild, with their positions unchanged.
C3: A-ASM-1 MUST NOT copy geometry into the document for an instance.
C4: A-ASM-1 MUST keep an instance whose source cannot be found, with its position and joints.
C5: A-ASM-1 MUST report it as missing.
C6: A-DOC-1 MUST make inserting, moving, renaming and deleting instances undoable.
C7: A-DOC-1 MUST remove the joints of a deleted instance in the same step.
V1: Editing one side plate changes both plates of the gantry.
<!-- file: TC-1.md -->
---
id: TC-1
title: Two plates, one part
verifies: [C1, C2, C3]
---

**Runner.** GoogleTest (core)

**Given** a 200 x 120 x 12 mm plate placed twice, the second turned by 180 degrees at X = 300.

**When** a 10 mm hole is added to the plate, and the project is saved.

**Then** both instances have the hole, both positions are equal to before, and the file holds one plate and two references.
<!-- file: TC-2.md -->
---
id: TC-2
title: A lost source
verifies: [C4, C5]
---

**Runner.** GoogleTest (core)

**Given** an instance of a linked file that has been deleted, with a fixed joint.

**When** the project is opened.

**Then** the instance is marked missing at its place, its joint is kept, and the rest of the assembly can be used.
<!-- file: TC-3.md -->
---
id: TC-3
title: Delete and undo
verifies: [C6, C7]
---

**Runner.** GoogleTest (core)

**Given** an instance with two joints.

**When** it is deleted, and then undo is run.

**Then** the joints go with it, and the instance and both joints come back.
<!-- file: prose.md -->
**Requirement.** A placed part is a reference to its source and a position. It holds no geometry of its own, so a change to the source appears at every place.

- The assembly solver must store an instance as a source reference (part, library component, board, linked file or sub-assembly), a position and rotation, a size choice where the source has one, its insert mode and its name.
- The assembly solver must show a change to the source in all of its instances after the next rebuild, with their positions unchanged.
- The assembly solver must not copy geometry into the document for an instance.
- The assembly solver must keep an instance whose source cannot be found, with its position and joints, and must report it as missing.
- The document store must make inserting, moving, renaming and deleting instances undoable, and must remove the joints of a deleted instance in the same step.

**Rationale.** "Instances hold only a transform and a source reference, keeping large assemblies light" (SRC-15#p45).

**Verification.** GoogleTest compares positions and geometry after an edit, and reads the saved file. Editing one side plate changes both plates of the gantry.
