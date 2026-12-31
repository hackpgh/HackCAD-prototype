---
id: R-PRT-005
title: Filament list with grams
status: active
version: pending
rev: 1
page: REQ.PRT
slot: reqs
order: 5
source: [F-PRT-2.C3, F-PRT-2.C5, F-PRT-2.AC1, F-PRT-2.AC4]
constrained_by: [A-PRT-1, A-PROF-1, A-UI-1, A-DOC-1]
design: [SCR-PRINT-01.E2, SCR-PRINT-01.S5]
requires: [R-PRT-004]
hash: 02ff21e5ce0d
pins: [specification@0.21.4]
refs: [A-DOC-1, A-PROF-1, A-PRT-1, A-UI-1, R-ASM-010]
---

C1: A-DOC-1 MUST store, for each slot of the project's printer, a material from the filament list and a colour; the default is PLA in white.
C2: A-PROF-1 MUST ship the materials PLA, PETG, ABS, ASA and TPU, each with a density in g/cm³ and the source of that density.
C3: A-PRT-1 MUST estimate a body's printed volume as min(V, A × 1.2 mm) plus 15 % of the rest of V, where V is its volume and A its surface area, and its grams as that volume times the density of its slot's material.
C4: A-PRT-1 MUST multiply a body's grams by its quantity and add them up per slot; a body with faces in other slots counts wholly in the body's slot.
C5: A-UI-1 MUST show each slot's total rounded to whole grams as "about 34 g", and "under 1 g" below 1 g.
C6: A-UI-1 MUST show the one-slot message when the printer has one slot and bodies use more than one.
C7: A-PRT-1 MUST print a body as often as its part is placed, by the count of R-ASM-010, and at least once, until the member chooses a quantity, and A-UI-1 says beside the quantity what Assembly needs.
V1: The estimate of known solids matches the formula and moves between slots when a body does.
