---
id: R-VIEW-006
title: Section view in the viewport
status: active
version: 0.2.0
rev: 0
page: REQ.VIEW
slot: reqs
order: 6
source: [F-VIEW-3.AC1, F-VIEW-3.AC2, F-VIEW-3.AC3, F-VIEW-3.C1, F-VIEW-3.C2, F-VIEW-3.C3, SRC-15#p18, SRC-18#p28]
constrained_by: [A-REND-1, A-UI-1]
design: [SCR-SHELL-07, UC-SHELL-04]
requires: [R-VIEW-002]
hash: 1d1ad45d98e1
pins: [specification@0.20.9]
---

C1: A-UI-1 MUST offer the planes front, top, right and any picked flat face, with an offset and "Flip".
C2: A-REND-1 MUST hide everything on one side of the plane and fill the cut faces with the body's colour and diagonal hatching.
C3: A-REND-1 MUST update the slice while the plane is dragged, at 30 frames per second or more for 500,000 triangles on the hardware floor.
C4: A-REND-1 MUST draw cut faces true to the geometry within 0.1 mm for bodies up to 500 mm.
C5: A-UI-1 MUST NOT add a feature, change the document or change any export because of a section.
C6: A-UI-1 MUST let selection and highlighting work on what is still visible, and ignore what is hidden.
C7: A-UI-1 MUST show that a section is on after its panel is closed, and end it with "Close section".
V1: A 2 mm wall shows as a filled band 2 mm wide.
<!-- file: TC-1.md -->
---
id: TC-1
title: A wall measured on screen
verifies: [C1, C2, C4]
---

Qt Test, shell.

**Given** a closed 40 × 40 × 40 mm box with a 2 mm wall, orthographic, at 10 px per mm.
**When** a section through the middle of the front plane is shown, and then a typed offset of 5 mm and "Flip".
**Then** the filled band is 20 ± 1 px wide on every side and hatched; the interior is empty; after the offset the plane is 5 mm further; and after Flip the other half shows.
<!-- file: TC-2.md -->
---
id: TC-2
title: Only a view
verifies: [C5, C6, C7]
---

Qt Test, shell.

**Given** the box with a section, and a second body completely on the hidden side.
**When** the hidden body's place is clicked, an STL is exported, the panel is closed with "Done", and the chip's "Close section" is clicked.
**Then** nothing is selected; the STL equals one exported without a section; the document text and undo list are unchanged; the chip showed "Section on"; and at the end both bodies are whole.
<!-- file: TC-3.md -->
---
id: TC-3
title: Smooth while dragging
verifies: [C3]
---

Benchmark in CI (trend), and manual on the lab PC before 1.0 (limit).

**Given** a model of 500,000 triangles.
**When** the plane is dragged from end to end in 5 s.
**Then** the mean rate is 30 fps or more on the lab PC, and at most 10 % below the stored value in CI.
<!-- file: prose.md -->
**Requirement.** View ▸ Section slices the view along the front, top or right plane or a picked flat face. The plane can be moved by dragging or by typing an offset, and flipped. Everything on one side is hidden, and the cut faces are filled in the body's colour with diagonal hatching. The slice follows the drag smoothly and is accurate to 0.1 mm for parts up to 500 mm (assumed). Nothing changes in the model, its history or any export. Only what is still visible can be picked. A chip shows that a section is on until "Close section" is clicked.

Section views on drawing sheets belong to F-DRW-2.

**Rationale.** Walls, lips and gaps can be checked before printing. The fit preview uses the same slice (UF-16).

**Verification.** Qt Test that measures the drawn section.
