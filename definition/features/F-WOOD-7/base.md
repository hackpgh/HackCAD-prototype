---
id: F-WOOD-7
title: Plans, cut list, lumber order, sheet layout
status: active
version: 0.2.0
rev: 0
page: FEAT.WOOD
slot: features
order: 7
source: [SRC-15#p6, SRC-15#p11, SRC-15#p19, SRC-15#p22, SRC-15#p27, SRC-16#p20, SRC-20#p17, SRC-23#p18, SRC-26#p17, SRC-26#p18]
requires: [F-WOOD-2, F-FAB-1, F-DRW-1, F-XCH-4]
hash: 4d4b70d2c861
pins: [definition@0.12.3]
---

G1: Between a finished model and the first cut lie a cut list, a shopping list and drawings, which members now make by hand.
C1: Must: a cut list comes from the parts, grouped by stock, with sizes, grain and quantity (WW-2, WW-5).
C2: Must: the board feet of the project are worked out from its lumber (WW-5).
C3: Should: a lumber order works back from finished to rough sizes and adds waste (TU-9).
C4: Could: waste is set by the grade of the lumber (UF-53).
C5: Should: parts are laid out on real sheets with the saw's cut between them and the grain respected (WW-6).
C6: Must: plans print on Letter or Tabloid with an overview, a page per part with fractional dimensions, and the cut list (WW-5).
C7: Must: a curved part can have a 1:1 template page (SRC-15#p6).
AC1: The router table's cut list shows one 20 × 14 in part from one sheet of 3/4 in MDF (UC-1) (SRC-20#p17, step 15).
AC2: The coffee table's order reads Walnut 4/4 12 bd ft, Maple 12/4 6 bd ft and Maple 1/8 in one piece 8 × 8 in, at 20 % waste for FAS (UC-1) (SRC-26#p17, step 16).
AC3: The mill stand's 3/4 in parts fit on one 48 × 96 in sheet with a 1/8 in saw cut, with the drawer fronts' grain all one way (UC-2) (SRC-23#p18, step 17).
AC4: The coffee table's plan set has four sheets, overall, exploded, leg and joinery, in one file (UC-3) (SRC-26#p18, step 17).
AC5: Every part that is cut from stock has its own page with fractional dimensions to 1/32 in (UC-3) (WW-5).
AC6: Changing the table's length changes the cut list, the order and the plans without further work (UC-1, UC-3) (SRC-26#p19, step 18).
<!-- file: prose.md -->
**Problem.** The model is done, but the saw needs a list, the lumber yard sells by the board foot, and the bench needs drawings.

**Change.** All of it comes from the model. The cut list groups parts by stock, with grain and quantity. The lumber order goes back to rough sizes and adds waste for the lumber's grade. The sheet layout shows how the parts fit on real 4 × 8 sheets, saw cuts included. Plans print as a set: the whole thing, the exploded view, a page per part and the joints. Nothing is stored as a list, so nothing goes out of date.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Know what to buy
---

**Actor:** a woodworker before going to the lumber yard. **Precondition:** the parts are cut from stock.

**Goal:** one list of what to buy, with enough for mistakes.

**Outcome:** a cut list and an order in board feet, sheets and pieces.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Get the most from a sheet
---

**Actor:** a woodworker at the table saw. **Precondition:** the project has sheet parts.

**Goal:** as few sheets as possible, with the grain right.

**Outcome:** a printed layout per sheet, with labelled parts.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Print plans for the shop
---

**Actor:** a woodworker going to the shop. **Precondition:** the model is finished.

**Goal:** paper that has everything needed to build it.

**Outcome:** one document with overview, parts, joints and cut list.
