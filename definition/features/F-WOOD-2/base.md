---
id: F-WOOD-2
title: Cut parts from stock with grain
status: active
version: 0.2.0
rev: 0
page: FEAT.WOOD
slot: features
order: 2
source: [SRC-15#p6, SRC-15#p19, SRC-15#p23, SRC-15#p25, SRC-16#p20, SRC-20#p5]
requires: [F-WOOD-1, F-FEAT-1]
hash: 623de5412820
pins: [definition@0.8.0]
---

G1: A part drawn as a plain box forgets which sheet it came from and which way its grain runs, so the cut list must be made by hand.
C1: Must: a part is cut from a stock by giving two sizes, and keeps its stock, grain direction and cuts (WW-2).
C2: Should: the grain direction is visible while drawing, and its choices are named by the part's edges (UF-29).
C3: Could: saw cut width and grain handling start from the space's saw and are explained in one line (UF-08).
AC1: A member cuts a 20 × 14 in table top, 3/4 in thick, from the MDF sheet by typing two numbers (UC-1) (SRC-20#p5, step 3).
AC2: While the rectangle is drawn its grain arrow is visible, and the grain reads "along the 20 in side" (UC-1) (SRC-20#p5, step 3).
AC3: The part appears in the cut list with its stock, size and grain, without further input (UC-1) (WW-2).
AC4: A part larger than its stock is refused with the reason (UC-1).
AC5: The saw's 1/8 in cut width is already filled in, and one line explains it (UC-1) (SRC-23#p18, step 17; UF-08).
<!-- file: prose.md -->
**Problem.** "Grain: along width" means nothing before the part exists, and a box with the right size still does not say what it is made of.

**Change.** Parts are cut from a stock, as in the shop. The member drags a rectangle on the sheet, or cuts a length from a board, and types the sizes. An arrow shows the grain while they draw, and the choices are named by the edges of the part, such as "along the 20 in side". The part remembers its stock, grain and cuts, so the cut list makes itself.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Cut a part from a sheet or board
---

**Actor:** a woodworker. **Precondition:** a stock has been chosen.

**Goal:** a part of the right size, from the right material, with the grain the right way.

**Outcome:** a part linked to its stock and grain, ready for joints and the cut list.
