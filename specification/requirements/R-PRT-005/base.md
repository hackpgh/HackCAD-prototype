---
id: R-PRT-005
title: Filament list with grams
status: active
version: 0.2.0
rev: 0
page: REQ.PRT
slot: reqs
order: 5
source: [F-PRT-2.C3, F-PRT-2.C5, F-PRT-2.AC1, F-PRT-2.AC4]
constrained_by: [A-PRT-1, A-PROF-1, A-UI-1, A-DOC-1]
design: [SCR-PRINT-01.E2, SCR-PRINT-01.S5]
requires: [R-PRT-004]
hash: 748379eeb4b9
pins: [specification@0.21.4]
---

C1: A-DOC-1 MUST store, for each slot of the project's printer, a material from the filament list and a colour; the default is PLA in white.
C2: A-PROF-1 MUST ship the materials PLA, PETG, ABS, ASA and TPU, each with a density in g/cm³ and the source of that density.
C3: A-PRT-1 MUST estimate a body's printed volume as min(V, A × 1.2 mm) plus 15 % of the rest of V, where V is its volume and A its surface area, and its grams as that volume times the density of its slot's material.
C4: A-PRT-1 MUST multiply a body's grams by its quantity and add them up per slot; a body with faces in other slots counts wholly in the body's slot.
C5: A-UI-1 MUST show each slot's total rounded to whole grams as "about 34 g", and "under 1 g" below 1 g.
C6: A-UI-1 MUST show the one-slot message when the printer has one slot and bodies use more than one.
V1: The estimate of known solids matches the formula and moves between slots when a body does.
<!-- file: TC-1.md -->
---
id: TC-1
title: Grams of a cube and a thin plate
verifies: [C2, C3]
---

GoogleTest, PLA at 1.24 g/cm³.

**Given** a 20 mm cube (V = 8000 mm³, A = 2400 mm²) and a 100 × 100 × 1 mm plate (V = 10000 mm³, A = 20400 mm²),
**when** the grams are estimated,
**then** the cube is 4.52 g ± 0.01 (2880 mm³ of skin and 768 mm³ of infill) and the plate 12.40 g ± 0.01 (all skin).
<!-- file: TC-2.md -->
---
id: TC-2
title: Totals follow slots and quantity
verifies: [C1, C4]
---

GoogleTest.

**Given** two 20 mm cubes in slot 1 (PLA), one with quantity 3,
**when** the cube with quantity 3 is moved to slot 2, set to PETG at 1.27 g/cm³,
**then** slot 1 goes from 18.09 g to 4.52 g and slot 2 from 0 to 13.90 g (± 0.02).
<!-- file: TC-3.md -->
---
id: TC-3
title: What the list says
verifies: [C5, C6]
---

Qt Test.

**Given** the MK4, one 20 mm cube in white and one 5 mm cube,
**when** the list is shown, and then the small cube is set to slot 2,
**then** the row reads "about 5 g", and after the change the one-colour message appears.
<!-- file: prose.md -->
**Requirement.** The Filaments list has one row per slot of the printer. The member sets the material (PLA, PETG, ABS, ASA or TPU) and the colour; a new project starts with white PLA. Each row shows about how many grams the project needs. The estimate assumes walls 1.2 mm thick and 15 % infill: the volume of a 1.2 mm skin (never more than the whole volume), plus 15 % of what is inside, times the material's density and the quantity. A body counts wholly in its own slot, even if a face has another colour. Totals read "about 34 g", or "under 1 g". On a printer with one slot, using several colours shows a note that bodies are grouped by colour on separate plates.

**Rationale.** The number is for knowing whether a spool will do (SRC-24#p22); the slicer gives the exact one. The wall and infill figures are assumed, as common slicer defaults. Densities are not in the sources: PLA 1.24, PETG 1.27, ABS 1.04, ASA 1.07 and TPU 1.21 g/cm³ are the starting values, to verify against filament makers' data sheets.

**Verification.** GoogleTest on solids with known volume and area.
