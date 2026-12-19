---
id: R-SKT-038
title: The Sketches panel lists every sketch
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 38
source: [F-SKT-10.C1, F-SKT-10.AC1]
constrained_by: [A-DOC-1, A-REND-1, A-UI-1]
design: [SCR-SKETCH-06.E1, SCR-SKETCH-06.E2, SCR-SKETCH-06.E3, SCR-SKETCH-06.S1, SCR-SKETCH-06.S2, SCR-SKETCH-06.I2]
hash: 9c50f61f1c49
pins: [specification@0.17.2]
---

C1: A-UI-1 MUST list every sketch of the project in a Sketches tab beside the model tree, with a thumbnail, its name, its part and its use count.
C2: A-DOC-1 MUST count as uses of a sketch the features built from it, its linked instances and its reference overlays.
C3: A-UI-1 MUST filter the list by part, by tag, and by used or not used, where several filters must all match.
C4: A-DOC-1 MUST let the member give a sketch tags.
C5: A-REND-1 MUST draw each thumbnail as the sketch seen straight on, 160 × 110 px, and redraw it only after the sketch has changed.
C6: A-UI-1 MUST open a sketch for editing on a double-click of its card.
C7: A-UI-1 MUST show "No sketches yet · Click a face and press S to draw one" in a project without sketches, and "No sketch matches" with Clear filters when the filters leave nothing.
V1: In a project of five sketches in two parts, the cards, the counts and each filter's result are read.
<!-- file: TC-1.md -->
---
id: TC-1
title: Five sketches in two parts
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** the parts Case (three sketches) and Board (two). One case sketch feeds an extrude and is shown as a reference in a board sketch; one has no uses.

**When** the Sketches tab opens.

**Then** there are five cards with a thumbnail, a name and a part; those two cards read "Used 2 times" and "Not used".
<!-- file: TC-2.md -->
---
id: TC-2
title: Filters combine
verifies: [C3, C4]
---

Framework: Qt Test.

**Given** the same project with the tag "openings" on one case sketch and one board sketch.

**When** the part Case is chosen, then the tag "openings" as well, then Not used as well.

**Then** three cards remain, then one, then none, with "No sketch matches" and Clear filters.
<!-- file: TC-3.md -->
---
id: TC-3
title: Pictures only when needed
verifies: [C5]
---

Framework: GoogleTest.

**Given** the five thumbnails in the cache.

**When** one sketch's circle is enlarged and the list is drawn again.

**Then** one thumbnail was rendered, at 160 × 110.
<!-- file: TC-4.md -->
---
id: TC-4
title: Open, and an empty project
verifies: [C6, C7]
---

Framework: Qt Test.

**Given** the project, and then a new one.

**When** a card is double-clicked; the new project's tab is opened.

**Then** sketch mode opens for that sketch; the new project reads "No sketches yet · Click a face and press S to draw one".
<!-- file: prose.md -->
**Requirement.** The Sketches tab, beside the model tree, shows a card for every sketch in the project: its picture, its name, the part it is in and how often it is used. Solids built from it, linked copies and references all count as uses. Sketches can be tagged, and the list can be narrowed by part, by tag and by used or not used, also combined.

Double-clicking a card opens the sketch. The picture is the sketch seen straight on, at the size of the history's step pictures (160 × 110 px), and is redrawn only when the sketch changes. An empty list says how to begin.

**Rationale.** UF-87. Members recognise a shape faster than the name "Sketch 7", so the picture comes first. The use count warns that a change will have consequences.

**Verification.** In a project of five sketches in two parts, the cards, the counts and each filter's result are read.

- TC-1 (Qt Test): Five sketches in two parts.
- TC-2 (Qt Test): Filters combine.
- TC-3 (GoogleTest): Pictures only when needed.
- TC-4 (Qt Test): Open, and an empty project.
