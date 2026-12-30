---
id: F-WOOD-6
title: Inlay
status: active
version: 0.12.4
rev: 1
page: FEAT.WOOD
slot: features
order: 6
source: [SRC-15#p27, SRC-26#p15]
requires: [F-WOOD-2, F-FEAT-11]
hash: c11f62c470c0
pins: [definition@0.12.3]
refs: [F-CAM-2, F-FEAT-11, UC-1]
---

G1: An inlay is two parts that must match closely, and a round bit cannot cut the sharp corners of most artwork.
C1: Must: an inlay's pocket and its insert are made from one shape in one step, the insert smaller by the chosen fit.
C2: Should: the fit is chosen in words, Tight (glue-in), Standard or Loose, with its number shown: 0.002, 0.005 or 0.010 in on every side, Standard by default, and the number can be changed (UF-52).
C3: Should: inside corners are rounded to what a bit can cut, and the bit that sets the limit is shown (UF-52).
AC1: A compass rose 6 in across gives a pocket 1/8 in deep in the walnut and a maple insert 0.005 in smaller on each side (UC-1) (SRC-26#p15, step 14).
AC2: Sharp points are rounded to 1/16 in, in the pocket and the insert alike (UC-1) (SRC-26#p15, step 14).
AC3: Changing the shape or the fit changes both parts (UC-1).
N1: Bringing in the artwork belongs to F-FEAT-11, which is built in the same stage; cutting it belongs to F-CAM-2.
