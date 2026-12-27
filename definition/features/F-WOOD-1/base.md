---
id: F-WOOD-1
title: Stock library
status: active
version: 0.2.0
rev: 0
page: FEAT.WOOD
slot: features
order: 1
source: [SRC-15#p6, SRC-15#p19, SRC-15#p25, SRC-15#p50, SRC-20#p4, SRC-23#p5, SRC-26#p4]
requires: [F-LIB-1, F-PRM-2]
hash: 5b2ed979f70d
pins: [definition@0.11.2]
---

G1: A 2×4 is not 2 by 4 inches and 3/4 in plywood is not 3/4 in thick; joints drawn from the names do not fit.
C1: Must: the app has a library of dimensional lumber and sheet goods with nominal and actual sizes (WW-1).
C2: Must: a space can edit and add sizes to match its suppliers (WW-1).
C3: Must: the actual thickness of the project's stock can be used by name in any number field.
C4: Should: one action makes a stock the project's stock or the selected part's stock (UF-28).
C5: Should: rough lumber is listed with the size it will be milled to, and both sizes are kept (TU-9).
AC1: The 2×4 is 1.5 × 3.5 in, and 3/4 in plywood shows its actual thickness beside its name (UC-1) (SRC-15#p6).
AC2: A member makes 3/4 in MDF the stock of the project from its card, and a 4 × 8 ft sheet, 0.75 in thick, is there to cut from (UC-1) (SRC-20#p4, step 2).
AC3: With 3/4 in birch plywood as project stock, stock.thickness is 0.71 in (UC-1) (SRC-23#p5, step 4).
AC4: Walnut 4/4 milled to 3/4 and maple 12/4 milled to a 2 1/4 in square appear in the project's stock with their rough and milled sizes (UC-2) (SRC-26#p4, step 3).
AC5: Changing the thickness of a stock changes every part and joint made from it (UC-1).
N1: The sources give 3/4 in plywood as 23/32 in (SRC-15#p6) and as 0.71 in (SRC-23#p5, SRC-18#p5). Both are kept: plain plywood is 23/32 in, birch plywood 0.71 in.
<!-- file: prose.md -->
**Problem.** Lumber is sold by names, not sizes. Members who type 3/4 for plywood find that nothing fits the dadoes they cut.

**Change.** The library has the common lumber and sheets with their real sizes next to their names, and a space can edit them to match its supplier. One click makes a stock the project's stock; its true thickness is then available everywhere as `stock.thickness`. Rough boards can be listed with the size they will be milled to, so that joints use the milled size and the shopping list uses the rough one.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Start from what the store sells
---

**Actor:** a woodworker starting a project. **Precondition:** a project is open.

**Goal:** model with the sizes the wood really has.

**Outcome:** the project has a stock whose true thickness drives parts and joints.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Plan with rough lumber
---

**Actor:** a woodworker buying hardwood. **Precondition:** the lumber yard sells rough boards.

**Goal:** model the milled size, and know the rough size to buy.

**Outcome:** the stock entry holds both sizes.
