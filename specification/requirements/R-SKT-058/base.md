---
id: R-SKT-058
title: A polygon can be turned after it is drawn
status: active
version: 0.21.0
rev: 0
page: REQ.SKT
slot: reqs
order: 58
hash: aab5bc4c5620
source: [F-SKT-2.C6, F-SKT-2.AC10, SRC-44]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-052]
design: [SCR-SKETCH-02.E8, SCR-SKETCH-02.S8, SCR-SKETCH-02.S9, SCR-SKETCH-02.I7]
refs: [A-DOC-1, A-SOLV-1, A-UI-1, R-SKT-052]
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
<!-- file: TC-1.md -->
---
id: TC-1
title: A hexagon is turned by typing and by the button
verifies: [C1, C2, C4, C8]
---

Framework: Qt Test.

**Given** a sketch with a hexagon of width 40 mm centred at (10, 5), first corner at 0°, its centre dimensioned from the origin, no tool on.

**When** a side is right-clicked and Turn polygon… chosen; 30 is typed and Enter pressed; Turn is clicked; undo is pressed twice.

**Then** Angle has the focus and shows 0°; after Enter the first corner is at 30° and a side is vertical; after Turn it is at 60°; the centre stays at (10, 5) and the width at 40 mm within 1e-6 mm; each change is one undo step, and after two undos the first corner is at 0° and the angle is free.
<!-- file: TC-2.md -->
---
id: TC-2
title: A direction held by another rule
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** a hexagon whose bottom side is horizontal by a rule, and one without such a rule whose corner lies on a locked point.

**When** the first is selected; its rule is removed; then for the second an angle is typed that would take its corner off the point.

**Then** for the first, Angle is grey, Turn is off and the line reads "Held by: " and the words the rule has in the list, such as "Line 6 is horizontal"; without the rule both are available; the second is refused with the reason under the field, and the sketch is unchanged.
<!-- file: TC-3.md -->
---
id: TC-3
title: A held angle stays through other changes
verifies: [C3, C7]
---

Framework: GoogleTest.

**Given** a hexagon with its angle held by the parameter tilt = 15°.

**When** its number of sides becomes 8, its width 50 mm, the project is written and read again, tilt becomes 20°, and the size is removed.

**Then** the first corner is at 15° until tilt changes and then at 20°; the angle is among the rules of the sketch; after it is removed the polygon has one more degree of freedom.
<!-- file: TC-4.md -->
---
id: TC-4
title: Enter holds the angle that is shown
verifies: [C4, C6, C9]
---

Framework: Qt Test.

**Given** a hexagon of width 40 mm centred at (10, 5), first corner at 0°, its angle free.

**When** Angle gets the focus and is left; Enter is pressed in it twice; 15*3 is entered; Turn is clicked; 400 is entered.

**Then** leaving adds no rule; the first Enter adds one and the second none; the first corner is at 45° after the formula and at 75° after Turn, where the field shows 75°; 400 is refused with the reason under the field, and the first corner stays at 75°.
<!-- file: prose.md -->
**Requirement.** A selected polygon shows its angle beside its number of sides and its width. Typing another one turns it about its centre, and the angle then holds like any size. A button turns it by half a corner, from a corner on top to a flat side on top. Where another rule already sets the direction, the field is grey and says which rule it is.

**Rationale.** The direction of a polygon was set by the second click that drew it, and testers found no way to change it afterwards (SRC-44). For a nut pocket the direction matters: it decides whether the nut goes in with a flat side or with a corner first.

**Verification.** The corners are read after each change.

- TC-1 (Qt Test): A hexagon is turned by typing and by the button.
- TC-2 (Qt Test): A direction held by another rule.
- TC-3 (GoogleTest): A held angle stays through other changes.
- TC-4 (Qt Test): Enter holds the angle that is shown.
