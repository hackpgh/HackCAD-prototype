---
id: R-WOOD-001
title: Lumber and sheet stock with true sizes
status: active
version: pending
rev: 3
page: REQ.WOOD
slot: reqs
order: 1
source: [F-WOOD-1.C1, F-WOOD-1.C2, F-WOOD-1.AC1, F-WOOD-1.AC6]
constrained_by: [A-LIB-1, A-UI-1, M-STOCK-1]
design: [SCR-WOOD-01.E1, SCR-WOOD-01.E6, SCR-WOOD-01.E7, SCR-WOOD-01.E8, SCR-WOOD-01.S2, SCR-WOOD-01.S3, SCR-WOOD-01.I3, SCR-WOOD-01.A1, UXR-WOOD-001]
hash: 784a523261af
pins: [specification@0.21.1]
refs: [A-LIB-1, A-UI-1, R-MACH-001]
---

C1: A-LIB-1 MUST hold each stock with: name, form (board, rough board or sheet; those of metal are in R-MACH-001), material, nominal and actual thickness and width, the lengths or sheet size sold, whether it has grain, the source of its sizes, and a note where that source does not confirm a size or leaves it open.
C2: A-LIB-1 MUST ship softwood boards 1×2, 1×3, 1×4, 1×6, 1×8, 1×10 and 1×12 and 2×2, 2×3, 2×4, 2×6, 2×8, 2×10 and 2×12, in lengths of 96 in.
C3: A-LIB-1 MUST ship sheets of 48 × 96 in: plywood 1/4, 1/2 and 3/4 in, birch plywood 3/4 in, MDF 1/4, 1/2 and 3/4 in and hardboard 1/8 and 1/4 in; 3/4 in plywood has an actual thickness of 23/32 in, 3/4 in birch plywood 0.71 in and 3/4 in MDF 0.75 in.
C4: A-LIB-1 MUST ship rough hardwood boards in the thicknesses 4/4, 5/4, 6/4, 8/4 and 12/4 (1, 1 1/4, 1 1/2, 2 and 3 in) for walnut, maple, oak and cherry, 6 in wide and 96 in long, with the note that boards come in random widths and are to be measured.
C5: A-LIB-1 MUST let a space and a member each override the actual sizes of an entry and add entries, the member's own counting before those of the space, and keep the value below to return to.
C6: A-LIB-1 MUST refuse a size that is not greater than 0, naming the field.
C7: A-UI-1 MUST show the actual size under the name on every stock card.
C8: A-LIB-1 MUST serve the space's entries from a local copy while the space folder is away, and the member's own entries always.
C9: A-LIB-1 MUST refuse a change of the space's entries, with the reason, when the space asks for approval and the member cannot give it, or the folder is away or cannot be written to.
C10: A-LIB-1 MUST ignore a file with a faulty entry and name the file and the field.
C11: A-UI-1 MUST read and write the stock library in the background, so that the window never waits for a folder.
C12: A-UI-1 MUST write a size of a stock as a fraction of an inch where it is a whole number of 1/32 in and with decimals where it is not, and show the decimal of a fraction on hover.
V1: The shipped table matches its reference values, and overrides are kept apart from it.
