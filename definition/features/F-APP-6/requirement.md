---
id: F-APP-6
title: Names for parts, sketches and steps
status: active
version: 0.11.2
rev: 1
page: FEAT.APP
slot: features
order: 6
source: [SRC-41]
requires: [F-APP-2, F-HIST-1]
hash: cac331176fc1
refs: [F-HIST-1, F-SKT-2, F-VIEW-1, UC-1]
pins: [definition@0.12.1]
---

G1: A member can give each part, sketch and step a name that says what it is, so that "Lid", "Hinge holes" and "Front panel" stand where "Part 1", "Sketch 4" and "Extrude 2" did (SRC-41).
C1: A member can rename a part, a sketch or a step where its name is listed, without opening anything first. Must.
C2: A member can rename the selected part, sketch or step in its properties, and the open sketch beside its rules. Must.
C3: A name is never empty, and two parts, or two sketches or steps of one project, never share a name. Must.
C4: A new name shows at once everywhere the thing is named, and renaming can be undone like any other change. Must.
AC1: Double-clicking the name of a sketch or a part where the project's parts and sketches are listed lets the member type a new name, which then stands in that list, in the history and on the sketch's label in the 3D view (UC-1). (SRC-41)
AC2: Expanding or collapsing a part in that list works as before and starts no rename (UC-1). (SRC-41)
AC3: The open sketch's name can be changed in its properties, where its rules are listed (UC-1). (SRC-41)
AC4: An empty name, or a name another part (or another sketch or step) already has, is refused with a reason of at most eight words, and the old name stays (UC-1).
AC5: One undo after a rename brings back the old name everywhere (UC-1).
AC6: A sketch renamed by the member can still be opened for editing from the list (UC-1).
N1: Steps could already be renamed in the history (F-HIST-1); this feature brings the same to parts and sketches and to the lists and properties. The box-select and navigation changes of SRC-41 are F-VIEW-1's, the polygon's F-SKT-2's.
