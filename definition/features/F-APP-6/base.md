---
id: F-APP-6
title: Names for parts, sketches and steps
status: active
version: 0.9.0
rev: 0
page: FEAT.APP
slot: features
order: 6
source: [SRC-41]
requires: [F-APP-2, F-HIST-1]
hash: 6ef5cbc88537
---

G1: A member can give each part, sketch and step a name that says what it is, so that "Lid", "Hinge holes" and "Front panel" stand where "Part 1", "Sketch 4" and "Extrude 2" did (SRC-41).
C1: A member can rename a part, a sketch or a step where its name is listed, without opening anything first. Must.
C2: A member can rename the selected part, sketch or step in its properties, and the open sketch beside its rules. Must.
C3: A name is never empty, and two parts, or two sketches or steps of one project, never share a name. Must.
C4: A new name shows at once everywhere the thing is named, and renaming can be undone like any other change. Must.
AC1: Double-clicking the name of a sketch or a part where the project's parts and sketches are listed lets the member type a new name, which then stands in that list, in the history and on the sketch's label in the 3D view (UC-1). (SRC-41)
AC2: Expanding or collapsing a part in that list works as before and starts no rename (UC-1). (SRC-41)
AC3: The open sketch's name can be changed in its properties, where its rules are listed (UC-1). (SRC-41)
AC4: An empty name, or a name another part (or another sketch or step) already has, is refused with a reason in a few words, and the old name stays (UC-1).
AC5: One undo after a rename brings back the old name everywhere (UC-1).
AC6: A sketch renamed by the member can still be opened for editing from the list (UC-1).
N1: Steps could already be renamed in the history (F-HIST-1); this feature brings the same to parts and sketches and to the lists and properties. The box-select and navigation changes of SRC-41 are F-VIEW-1's, the polygon's F-SKT-2's.
<!-- file: prose.md -->
**Problem.** Every part and sketch got a number for a name ("Part 1", "Sketch 4") and there was no way to change it outside the history bar, so in a project of a dozen sketches a member could not tell which one held the hinge holes. Testers expected a double-click on the name in the list to rename it, and the name to be editable in the sketch's properties beside its rules (SRC-41).

**Change.** A double-click on a name in the list of parts and sketches turns it into a field; Enter keeps the new name and Esc keeps the old one. The arrow that opens and closes a part does what it always did. The properties of a selected part, sketch or step, and of the open sketch above its rules, have a Name field too. A name cannot be empty and cannot repeat another part's, or another sketch's or step's of the project; the reason is said in a few words. The new name shows at once in the lists, the history and the sketch's label in the 3D view, and one undo brings the old name back.

**Done when.** A sketch and a part are renamed from the list and from their properties, the names show everywhere, a bad name is refused with its reason, undo restores the old name, and the renamed sketch still opens for editing.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Give a sketch or a part a name that says what it is
---

**Actor.** A member working in a project with several parts and sketches.

**Precondition.** The project has at least one part or sketch with the name HackCAD gave it.

**Goal.** Call the sketch or part by what it is, such as "Hinge holes" or "Lid", so it can be found again.

**Outcome.** The new name stands everywhere the sketch or part is named, and the old name can be brought back with one undo.
