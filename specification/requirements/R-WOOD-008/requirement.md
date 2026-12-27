---
id: R-WOOD-008
title: Cabinet from its outside size
status: active
version: 0.21.3
rev: 2
page: REQ.WOOD
slot: reqs
order: 8
source: [F-WOOD-4.C1, F-WOOD-4.C2, F-WOOD-4.AC1, F-WOOD-4.AC2, F-WOOD-4.AC5, F-WOOD-4.AC6]
constrained_by: [A-EVAL-1, A-UI-1, M-FEAT-1]
design: [DLG-WOOD-01.E1, DLG-WOOD-01.E2, DLG-WOOD-01.E3, DLG-WOOD-01.S1, DLG-WOOD-01.S2, DLG-WOOD-01.I2, DLG-WOOD-01.I3, DLG-WOOD-01.I1, DLG-WOOD-01.A1]
requires: [R-WOOD-005]
hash: 555459d8055b
pins: [specification@0.19.16]
refs: [A-EVAL-1, A-UI-1]
---

C1: A-EVAL-1 MUST make from width, depth, height and a sheet stock five parts: left and right side, top, bottom and back, whose outer size is exactly the given one.
C2: A-EVAL-1 MUST make the sides depth × height, put the bottom in a dado and the top in a rabbet of the sides, both 1/4 in deep, and put the back in a groove 1/4 in deep and 1/4 in from the rear edge in all four.
C3: A-EVAL-1 MUST use the project stock for the panels and 1/4 in plywood for the back by default, and keep every part's stock, process and grain, with the grain of the sides running upwards.
C4: A-EVAL-1 MUST accept expressions for the three sizes and rebuild all panels when they change.
C5: A-EVAL-1 MUST let one panel's stock, front edge or joint be changed on its own, and keep that change when the cabinet is resized.
C6: A-UI-1 MUST list the five panels after OK, each with Edit joint and Edit panel, and highlight the panel of the row under the pointer; the list stands in the properties of every part of the cabinet.
C7: A-EVAL-1 MUST refuse a size at which the inside is not greater than 0 in any direction, and name the smallest that works.
V1: The mill stand's cabinet has the expected panel sizes, resizes as a whole, and keeps single changes.
