---
id: R-SKT-016
title: The sketch shows free, defined and in conflict
status: active
version: 0.2.0
rev: 0
page: REQ.SKT
slot: reqs
order: 16
source: [F-SKT-3.C3, F-SKT-3.AC3, F-SKT-3.AC5]
constrained_by: [A-REND-1, A-UI-1]
requires: [R-SKT-002, R-SKT-015]
design: [SCR-SKETCH-01.S2, SCR-SKETCH-01.S3, SCR-SKETCH-01.S4, SCR-SKETCH-01.A1, UXR-SKETCH-001]
hash: 059ca5793bb4
pins: [specification@0.10.1]
---

C1: A-REND-1 MUST draw free entities in blue with open handles, and fully defined ones in ink (black or white by theme) with solid handles.
C2: A-REND-1 MUST draw the entities and dimensions of an unresolved conflict in red with a warning triangle.
C3: A-REND-1 MUST draw projected geometry in dashed blue with a link mark, and construction geometry in thin dashes of its own state's colour.
C4: A-REND-1 MUST update the states in the frame that follows a solve.
C5: A-UI-1 MUST take every state from the solver's report of R-SKT-002, and not compute it a second time.
C6: A-REND-1 MUST keep the free, defined and conflict colours at a contrast of at least 3:1 against the canvas in the light, dark and high-contrast themes.
V1: State item names are read after each edit, and a greyscale capture keeps the states apart.
<!-- file: TC-1.md -->
---
id: TC-1
title: Blue becomes black
verifies: [C1, C4, C5]
---

Framework: Qt Test.

**Given** a rectangle drawn with the mouse.

**When** its width and height are typed, and Lock position is applied.

**Then** the four edges have the state `free` with open handles before, and `defined` with solid handles in the first frame after the last solve; the solver was called once per edit.
<!-- file: TC-2.md -->
---
id: TC-2
title: Taking a rule away
verifies: [C1]
---

Framework: Qt Test.

**Given** a defined rectangle.

**When** its height dimension is removed.

**Then** the top edge becomes `free`, and the bottom edge stays `defined`.
<!-- file: TC-3.md -->
---
id: TC-3
title: Conflict and projected styles
verifies: [C2, C3]
---

Framework: Qt Test.

**Given** a sketch with an unresolved width clash, a projected edge and a construction line.

**When** the canvas items are read.

**Then** the clashing dimensions have the style `conflict` with a triangle, the projected edge `projected` with a link mark, and the construction line thin dashes.
<!-- file: TC-4.md -->
---
id: TC-4
title: Contrast in every theme
verifies: [C6]
---

Framework: GoogleTest.

**Given** the colour tables of the light, dark and high-contrast themes.

**When** each state colour is compared with its canvas colour.

**Then** every contrast ratio is at least 3.0.
<!-- file: TC-M1.md -->
---
id: TC-M1
title: Readable without colour
verifies: [C1, C2, C3]
---

Manual check at HackPGH.

**Given** a sketch with free, defined, conflicting and projected lines, on a screen set to greyscale.

**When** someone who has not seen it before is asked which lines can move, which are fixed, which clash and which come from another part.

**Then** they name all four groups correctly.
<!-- file: prose.md -->
**Requirement.** Lines that can still move are blue with open handles. Lines that cannot are black (white on a dark background) with solid handles. Items in a clash are red with a warning triangle. Geometry projected from other parts is drawn in dashed blue with a link mark, and construction lines in thin dashes. The picture changes as soon as the sketch is solved.

Every state has a shape as well as a colour, and the colours keep a contrast of at least 3:1 in every theme, so the sketch also reads in greyscale or for someone who is colour-blind.

**Rationale.** SRC-27 shows projected geometry in dashed blue, while plain blue means free; the dashes and the link mark keep the two apart. SRC-15 asks for colour-blind-safe colours.

**Verification.** State item names are read after each edit, and a greyscale capture keeps the states apart.

- TC-1 (Qt Test): Blue becomes black.
- TC-2 (Qt Test): Taking a rule away.
- TC-3 (Qt Test): Conflict and projected styles.
- TC-4 (GoogleTest): Contrast in every theme.
- TC-M1 (manual): Readable without colour.
