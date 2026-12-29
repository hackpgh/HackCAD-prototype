---
id: R-DRW-010
title: General tolerance block and finish symbols
status: active
version: 0.2.0
rev: 0
page: REQ.DRW
slot: reqs
order: 10
source: [F-DRW-4.C1, F-DRW-4.C3, F-DRW-4.AC1, F-DRW-4.AC3]
constrained_by: [A-DRW-1, A-PROF-1, M-DRW-1]
design: [SCR-DRAW-01.E3, SCR-DRAW-01.E4]
requires: [R-DRW-003, R-MACH-006]
hash: b5cba1ab4e65
pins: [specification@0.21.3]
---

C1: A-PROF-1 MUST give the Shop drawing template a general tolerance of ±0.1 mm in millimetre documents and ±0.005 in in inch documents, with ±0.5° for angles.
C2: A-DRW-1 MUST write the general tolerance in the title block, as "Unless stated: ±0.1 mm, angles ±0.5°", and let the member change it for the sheet.
C3: A-DRW-1 MUST NOT write the general tolerance on a dimension that has its own tolerance or fit, nor in place of it.
C4: A-DRW-1 MUST draw the surface finish symbol with its Ra value once on each face marked as machined, in a view where that face is seen edge-on.
C5: A-DRW-1 MUST remove the symbol when the mark is removed, and show the new value when it changes.
V1: The block and the symbols match the template, the sheet's edit and the faces' marks.
<!-- file: TC-1.md -->
---
id: TC-1
title: Defaults and changes
verifies: [C1, C2, C3]
---

GoogleTest.

**Given** Shop drawing sheets in a millimetre and an inch document, the first with a plain dimension and one with ±0.02,
**when** they are made and the first sheet's tolerance is changed to ±0.2,
**then** the blocks read "Unless stated: ±0.1 mm, angles ±0.5°" and "Unless stated: ±0.005 in, angles ±0.5°", then the first ±0.2 mm; the second dimension still reads ±0.02 and the plain one shows no tolerance.
<!-- file: TC-2.md -->
---
id: TC-2
title: Finish symbols
verifies: [C4, C5]
---

GoogleTest.

**Given** a plate with its bottom face and one bore marked as machined, Ra 3.2, with front and top views and a section through the bore,
**when** the sheet is made, the bottom changes to Ra 1.6, and the bore's mark is removed,
**then** there are two symbols reading 3.2, then 1.6 and 3.2, then only 1.6.
<!-- file: prose.md -->
**Requirement.** A shop drawing says in its title block how exact the part must be where nothing else is written: "Unless stated: ±0.1 mm, angles ±0.5°", or ±0.005 in for inch drawings. The member can change it for a sheet. Dimensions with their own tolerance or fit keep it. Each face marked as machined carries the finish symbol with its roughness, such as Ra 3.2, once, in a view that shows the face from the side. Removing the mark removes the symbol.

**Rationale.** ±0.1 for machined faces is the value in SRC-22#p19. The inch and angle values are assumed, as common shop defaults. The template for castings, with two tolerances, is in R-MACH-009.

**Verification.** GoogleTest on the sheet's contents.
