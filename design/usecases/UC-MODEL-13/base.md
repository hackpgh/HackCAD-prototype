---
id: UC-MODEL-13
title: Name a sketch or a part
status: active
version: 0.14.0
rev: 0
maturity: draft
area: MODEL
persona: all
serves: [F-APP-6]
realizes: [F-APP-6.UC-1]
satisfies: [F-APP-6.AC1, F-APP-6.AC2, F-APP-6.AC3, F-APP-6.AC4, F-APP-6.AC5, F-APP-6.AC6]
screens: [SCR-MODEL-01, SCR-SKETCH-06, SCR-SKETCH-02, SCR-MODEL-02]
source: [SRC-41]
hash: 84b596e38d89
pins: [definition@0.10.1, design@0.15.4]
---

G1: Call a sketch or a part by what it is, such as "Hinge holes" or "Lid", and find it again by that name.
P1: The project has a part or a sketch, with the name HackCAD gave it ("Part 1", "Sketch 4").
T1: The member double-clicks the name of the sketch or part in the model tree or the Sketches tab (SCR-MODEL-01.E1, SCR-SKETCH-06.E3).
S1: The name turns into a field with the whole name selected (SCR-MODEL-01.I6).
S2: The member types the new name and presses Enter; the field closes and the row shows the new name.
S3: The new name stands at once in the Sketches tab, the history bar (SCR-MODEL-02.E1), the sketch's label in the 3D view (SCR-MODEL-01.E7) and the Name field of Properties.
X1: S2 — the name is empty, or another part (for a part) or another sketch or step of the project already has it → the field stays open with the reason under it, such as "Another sketch is called Hinge holes", and Enter does nothing until it is changed; Esc keeps the old name.
X2: S2 — the member presses Esc or clicks elsewhere → the old name stays.
X3: T1 — the member clicks the part's arrow instead → the part opens or closes as before, and no field appears.
X4: T1 — the sketch is open, or selected → the member types the name into the Name field at the top of Properties, above its constraints (SCR-SKETCH-02.E7), and Enter or leaving the field keeps it.
X5: S3 — the member undoes → the old name comes back everywhere in one step.
X6: T1 — the member wants to edit the sketch, not rename it → Enter on its row, or Edit sketch in the row's right-click menu, opens it (SCR-MODEL-01.I4).
O1: The sketch or part has the member's name everywhere it is named; the rename is one undo step.
<!-- file: prose.md -->
Testers expected to rename a sketch by double-clicking its name in the list, as in a file browser, and to find the name in the sketch's properties beside its rules (SRC-41). Before, a double-click on a sketch in the lists opened it for editing, and only steps in the history bar could be renamed. The double-click now renames; opening a sketch from the lists is Enter or Edit sketch in the row's menu, and the history bar and the sketch drawn in the 3D view still open it on a double-click.
