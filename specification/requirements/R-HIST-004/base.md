---
id: R-HIST-004
title: Name faces and edges by how they were made
status: active
version: 0.2.0
rev: 0
page: REQ.HIST
slot: reqs
order: 4
requires: [R-HIST-001]
source: [F-HIST-2.AC1, F-HIST-2.AC2]
constrained_by: [A-NAME-1, A-EVAL-1, A-KERN-1, M-FEAT-1, M-SKT-1, A-FILE-1]
hash: 7597cfadcd91
pins: [specification@0.10.1]
---

C1: A-NAME-1 MUST name every face by its generator path: the ID of the step that made it, the ID of the element it was made from, and its role, written like `extrude-7/line-3/side`.
C2: A-NAME-1 MUST build names only from IDs that are never reused in the document and never change with a display name or a position in the history.
C3: A-NAME-1 MUST NOT use a kernel index, a memory address, an iteration order or a coordinate in a name.
C4: A-NAME-1 MUST keep the name of a face that a later step trims, extends or moves, and MUST give a new name only to a face that a step creates.
C5: A-NAME-1 MUST name an edge by the sorted names of the faces that meet in it, and a corner by the sorted names of the faces that meet in it.
C6: A-NAME-1 MUST give every piece of a divided face the same name, and tell the pieces apart by the sorted names of their neighbouring faces.
C7: A-NAME-1 MUST keep all the names of faces that a step merges into one, and find that face by any of them.
C8: A-NAME-1 MUST give elements whose names are still equal after C5 and C6 a number and the mark weak.
C9: Every step type MUST return a name for every face of its result; A-EVAL-1 MUST give a face without one a weak name under the step's ID and write it to the log.
C10: A-NAME-1 MUST prefix the names of a copied shape with the ID of the copying step and the position of the copy, as in `pattern-9/2,1/extrude-7/line-3/side`.
C11: A-FILE-1 MUST store the version of the naming scheme with every document, and a new scheme version MUST come with a migration of the stored names.
V1: The names after an edit are compared with the names before it, for every step type.
<!-- file: TC-1.md -->
---
id: TC-1
title: Names of a simple part
verifies: [C1, C5]
---

GoogleTest.

**Given** a sketch with line-1 to line-4 (80 × 40 mm rectangle) and extrude-1 of 10 mm.

**When** the part is evaluated.

**Then** the six faces are `extrude-1/line-1/side` to `extrude-1/line-4/side`, `extrude-1/region(line-1,line-2,line-3,line-4)/start` and `…/end`; the twelve edges have twelve different names of two face names each, and the eight corners names of three.
<!-- file: TC-2.md -->
---
id: TC-2
title: Names survive edits, renames and reordering
verifies: [C2, C3, C4]
---

GoogleTest.

**Given** the part of TC-1 with a fillet of 2 mm on one vertical edge and an independent hole.

**When** in turn, the width becomes 120 mm, the extrude is renamed "Base", the hole is moved before the fillet, and the kernel adapter returns its faces in reversed order.

**Then** each time, every face has the same name as before and lies where the edit puts it.
<!-- file: TC-3.md -->
---
id: TC-3
title: Divided and merged faces
verifies: [C6, C7]
---

GoogleTest.

**Given** the part of TC-1.

**When** (a) a 10 mm wide slot is cut across the whole top; (b) instead, a second block is joined so that its side lies in the same plane as `extrude-1/line-1/side` and the two become one face.

**Then** (a) both top pieces have the name `…/end`, and their neighbour lists differ in line-2 and line-4; (b) the merged face is found by the name from extrude-1 and by the name from the second block.
<!-- file: TC-4.md -->
---
id: TC-4
title: Copies
verifies: [C10]
---

GoogleTest.

**Given** the part of TC-1 repeated 3 × 2 without merging.

**When** it is evaluated, and then the count becomes 4 × 2.

**Then** the copy at 2,1 has faces that begin with `pattern-2/2,1/extrude-1/`, and they keep these names after the change.
<!-- file: TC-5.md -->
---
id: TC-5
title: No face without a name
verifies: [C8, C9]
---

GoogleTest, repeated for every registered step type.

**Given** one small part per step type, and one step type in the test build that leaves a face unnamed.

**When** each is evaluated.

**Then** no real step type leaves a face unnamed or weak in its small part. The test step yields a weak name such as `teststep-1/unnamed#1` and a log line.
<!-- file: TC-6.md -->
---
id: TC-6
title: Scheme version and golden names
verifies: [C11]
---

GoogleTest on macOS, Linux and Windows.

**Given** a document saved with scheme version 1, a test scheme version 2 with a migration, and the stored list of names of the Gridfinity bin.

**When** the document is opened with version 2, and the bin is evaluated on each system.

**Then** all references of the document are found after the migration, and the bin's names equal the stored list on all three systems.
<!-- file: prose.md -->
**Requirement.** Each face is named after its origin: the step that made it, the sketch line or other element it came from, and its role in that step. `extrude-7/line-3/side` is the side face that step extrude-7 drew from line-3. Names use only IDs that are unique in the document and never reused; renaming a step or moving it in the history does not change them. Kernel numbers, memory order and coordinates never appear in a name.

An edge is named by the faces on both sides of it, and a corner by the faces that meet there. A face that is only trimmed, extended or moved keeps its name. When a cut divides a face, all pieces keep the name and are told apart by their neighbours. When two faces become one, the result answers to both names. Copies made by a pattern or a mirror carry the copying step and the position in front of the original name. If two elements still have the same name, they get a number and are marked weak; a weak name is never trusted by itself (R-HIST-005).

Roles per step type:

| Step | Made from | Roles |
|---|---|---|
| Extrude, push-pull | sketch curve; region (sorted IDs of its outline) | side; start, end |
| Revolve | sketch curve; region | side; start, end (under 360°) |
| Sweep, edge profile | profile curve and path segment | side; start, end |
| Loft | pair of profile curves | side; start, end |
| Fillet, chamfer | name of the edge; name of the corner | round or bevel; corner |
| Shell | name of the outer face | inner, rim; liner-outer, liner-inner, rib |
| Draft | — | faces keep their names |
| Hole | hole position ID | bore, head, bottom, cone |
| Thread, modelled | hole or face name | flank, crest, root |
| Split | name of the plane or face | cut; pin, dovetail or boss with number |
| Combine | — | faces keep their names |
| Text and artwork | outline ID | side, top |
| Library footprint | insert ID and element ID in the library part | as in the library part |

The document stores the version of this scheme. If the scheme changes, old names are migrated when the file is opened.

**Rationale.** Open CASCADE builds a new shape on every rebuild and numbers its faces in the order of an internal traversal, so a stored number points at another face after an edit. This is the known weakness of FreeCAD, and experience there shows two further traps that the clauses address: step types that return no names at all (C9), and names that depend on the order in which the kernel reports pieces (C3). Readable names make failures in the corpus easy to diagnose. The sources give the path form and ask for it from the first day (SRC-15#p45, SRC-15#p61).

**Verification.** For each step type a small part is built, an earlier value is changed, and the names are compared. The same names must come out on macOS, Linux and Windows.
