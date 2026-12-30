---
id: R-SKT-058
title: A polygon can be turned after it is drawn
status: active
version: 0.21.1
rev: 1
page: REQ.SKT
slot: reqs
order: 58
hash: 0b81d51d95e1
source: [F-SKT-2.C6, F-SKT-2.AC10, SRC-44, F-SKT-2.AC11]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-052]
design: [SCR-SKETCH-02.E8, SCR-SKETCH-02.S8, SCR-SKETCH-02.S9, SCR-SKETCH-02.I7]
refs: [A-DOC-1, A-SOLV-1, A-UI-1, R-SKT-052]
pins: [specification@0.21.4]
---

C1: A-UI-1 MUST show in "Angle", below "Width" in the Polygon section of R-SKT-052, the angle of the polygon's first corner about its centre, from the sketch's x axis and anticlockwise, from 0° up to but not including 360°, and accept there a number, a parameter or a formula as other angle fields do.
C2: A-DOC-1 MUST turn the polygon about its centre to an accepted angle as one undo step, keeping its centre, its width, its number of sides and the rules on them.
C3: A-SOLV-1 MUST hold an accepted angle as a size of the sketch, which is listed with its rules, can be changed or removed like another size, and leaves the angle free again when it is removed.
C4: A-UI-1 MUST turn the polygon by 180° divided by its number of sides on the button "Turn", as one undo step: an angle held by a number becomes the new number, one held by a parameter or a formula is replaced by the new number, and a free angle stays free.
C5: A-UI-1 MUST show the angle in grey, disable the field and "Turn", and name the rule under them, in the words the list of rules has for it, such as "Held by: Line 1 is horizontal", while a rule other than that of C3 sets the direction of the polygon.
C6: A-DOC-1 MUST refuse an angle below 0° or from 360° on, and one that the other rules of the sketch do not allow, with the reason under the field, and change nothing.
C7: A-DOC-1 MUST keep a held angle when the number of sides or the width changes, and after the project is saved and opened.
C8: A-UI-1 MUST offer "Turn polygon…" in the right-click menu of a polygon's side in an open sketch, which selects the polygon and puts the focus in "Angle".
C9: A-UI-1 MUST hold the angle shown in "Angle" as C3 does on Enter, also when it was not changed, and leave a free angle free when the field is left unchanged.
V1: A polygon turned in the panel moves its centre, changes its width, loses a rule or takes more than one undo.
