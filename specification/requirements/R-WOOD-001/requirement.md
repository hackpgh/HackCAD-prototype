---
id: R-WOOD-001
title: Lumber and sheet stock with true sizes
status: active
version: 0.2.0
rev: 0
page: REQ.WOOD
slot: reqs
order: 1
source: [F-WOOD-1.C1, F-WOOD-1.C2, F-WOOD-1.AC1]
constrained_by: [A-LIB-1, A-UI-1, M-STOCK-1]
design: [SCR-WOOD-01.E1, SCR-WOOD-01.E6, SCR-WOOD-01.S2, SCR-WOOD-01.S3, SCR-WOOD-01.I3, SCR-WOOD-01.A1, UXR-WOOD-001]
hash: 46c9e8306ae6
pins: [specification@0.10.15]
---

C1: A-LIB-1 MUST hold each stock with: name, form (board, rough board or sheet), material, nominal and actual thickness and width, the lengths or sheet size sold, whether it has grain, and the source of its sizes.
C2: A-LIB-1 MUST ship softwood boards 1×2, 1×3, 1×4, 1×6, 1×8, 1×10 and 1×12 and 2×2, 2×3, 2×4, 2×6, 2×8, 2×10 and 2×12, in lengths of 96 in.
C3: A-LIB-1 MUST ship sheets of 48 × 96 in: plywood 1/4, 1/2 and 3/4 in, birch plywood 3/4 in, MDF 1/4, 1/2 and 3/4 in and hardboard 1/8 and 1/4 in; 3/4 in plywood has an actual thickness of 23/32 in, 3/4 in birch plywood 0.71 in and 3/4 in MDF 0.75 in.
C4: A-LIB-1 MUST ship rough hardwood boards in the thicknesses 4/4, 5/4, 6/4, 8/4 and 12/4 (1, 1 1/4, 1 1/2, 2 and 3 in) for walnut, maple, oak and cherry.
C5: A-LIB-1 MUST let a space or a member override the actual sizes of an entry and add entries, keeping the shipped value to return to.
C6: A-LIB-1 MUST refuse a size that is not greater than 0, naming the field.
C7: A-UI-1 MUST show the actual size under the name on every stock card.
V1: The shipped table matches its reference values, and overrides are kept apart from it.
