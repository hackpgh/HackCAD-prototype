---
id: F-FEAT-5
title: Holes and threads
status: active
version: 0.2.0
rev: 0
page: FEAT.FEAT
slot: features
order: 5
requires: [F-FEAT-2, F-HIST-2, F-PRM-2]
source: [SRC-15#p16, SRC-18#p25, SRC-20#p10, SRC-20#p11, SRC-22#p8, SRC-27#p16, SRC-27#p17]
hash: ee729b0bbecf
pins: [definition@0.12.3]
---

G1: A member makes the right hole for a screw or an insert by naming the screw, not by looking up diameters.
C1: Holes are simple, counterbored, countersunk, tapped, for a heat-set insert, or a slot (Must, FT-2).
C2: The size comes from the chosen screw or insert; the clearance, head and thread sizes follow.
C3: A hole goes to a depth, or through the part, and is placed by typed coordinates, on a sketch point, or centred on another edge.
C4: A thread is either shown only, or modelled as real geometry for printing (Must, FT-2).
C5: A slot can follow a direction, so that a part can be adjusted.
AC1: A through hole of 1 1/2 in placed at X 10, Y 6 goes right through the board (UC-1) (SRC-20#p10, step 8).
AC2: Countersunk holes for a #10 flat-head screw leave the head flush with or below the surface (UC-1) (SRC-20#p11, step 9).
AC3: A tapped M5 hole 10 mm deep has its tap drill size and thread set by choosing M5 (UC-1) (SRC-22#p8, step 6).
AC4: A hole for a 1/4-20 heat-set insert takes its diameter and depth from the insert (UC-1) (SRC-27#p17, step 16).
AC5: A motor slot of ±1.5 mm lets the screw move 1.5 mm to each side along the chosen direction (UC-1) (SRC-27#p16, step 15).
AC6: Changing the screw from M3 to M4 updates all sizes of the hole; the member changes nothing else (UC-1).
N1: The full thread standards and the hole tables are F-MACH-3 and F-DRW-3. Sizing a hole from a part and a fit is F-FEAT-8.
