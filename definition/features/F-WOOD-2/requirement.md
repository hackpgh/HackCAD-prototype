---
id: F-WOOD-2
title: Cut parts from stock with grain
status: active
version: 0.12.3
rev: 1
page: FEAT.WOOD
slot: features
order: 2
source: [SRC-15#p6, SRC-15#p19, SRC-15#p23, SRC-15#p25, SRC-16#p20, SRC-20#p5]
requires: [F-WOOD-1, F-FEAT-1, F-FAB-1]
hash: fbf38b97b070
pins: [definition@0.8.0]
refs: [UC-1]
---

G1: A part drawn as a plain box forgets which sheet it came from and which way its grain runs, so the cut list must be made by hand.
C1: Must: a part is cut from a stock by giving two sizes, and keeps its stock, grain direction and cuts (WW-2).
C2: Should: the grain direction is visible while drawing, and its choices are named by the part's edges (UF-29).
C3: Could: saw cut width and grain handling start from the space's saw and are explained in one line (UF-08).
AC1: A member cuts a 20 × 14 in table top, 3/4 in thick, from the MDF sheet by typing two numbers (UC-1) (SRC-20#p5, step 3).
AC2: While the rectangle is drawn its grain arrow is visible, and the grain reads "along the 20 in side" (UC-1) (SRC-20#p5, step 3).
AC3: The part appears in the cut list with its stock, size and grain, without further input (UC-1) (WW-2).
AC4: A part longer or wider than the largest piece of its stock, in the way its grain runs, is refused and the size that is exceeded is named; a part of a stock without grain may lie either way until a direction is picked (UC-1).
AC5: The saw's 1/8 in cut width is already filled in, and one line explains it (UC-1) (SRC-23#p18, step 17; UF-08).
