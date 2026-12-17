---
id: R-HIST-004
title: Name faces and edges by how they were made
status: active
version: 0.10.14
rev: 1
page: REQ.HIST
slot: reqs
order: 4
requires: [R-HIST-001]
source: [F-HIST-2.AC1, F-HIST-2.AC2]
constrained_by: [A-NAME-1, A-EVAL-1, A-KERN-1, M-FEAT-1, M-SKT-1, A-FILE-1]
hash: 2a70546b440d
pins: [specification@0.10.15]
refs: [A-EVAL-1, A-FILE-1, A-NAME-1]
---

C1: A-NAME-1 MUST name every face by its generator path: the ID of the step that made it, the ID of the element it was made from, and its role, written like `extrude-7/line-3/side`.
C2: A-NAME-1 MUST build names only from IDs that are never reused in the document and never change with a display name or a position in the history.
C3: A-NAME-1 MUST NOT use a kernel index, a memory address, an iteration order or a coordinate in a name; only the number of C8 follows the places of the elements.
C4: A-NAME-1 MUST keep the name of a face that a later step trims, extends or moves, and MUST give a new name only to a face that a step creates.
C5: A-NAME-1 MUST name an edge by the sorted names of the faces that meet in it, and a corner by the sorted names of the faces that meet in it.
C6: A-NAME-1 MUST give every piece of a divided face the same name, and tell the pieces apart by the sorted names of their neighbouring faces.
C7: A-NAME-1 MUST keep all the names of faces that a step merges into one, and find that face by any of them.
C8: A-NAME-1 MUST give elements whose names are still equal after C5 and C6 a number in the order of their places, rounded to 0.0001 mm, and the mark weak.
C9: Every step type MUST return a name for every face of its result; A-EVAL-1 MUST give a face without one a weak name under the step's ID and write it to the log.
C10: A-NAME-1 MUST prefix the names of a copied shape with the ID of the copying step and the position of the copy, as in `pattern-9/2,1/extrude-7/line-3/side`.
C11: A-FILE-1 MUST store the version of the naming scheme with every document, and a new scheme version MUST come with a migration of the stored names.
C12: A-NAME-1 MUST replace the list of names inside a name by a checksum of it when the list is longer than 256 characters.
V1: The names after an edit are compared with the names before it, for every step type.
