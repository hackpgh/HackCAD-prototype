---
id: F-FEAT-7
title: Split a body
status: active
version: pending
rev: 2
page: FEAT.FEAT
slot: features
order: 7
requires: [F-FEAT-2, F-FEAT-5, F-HIST-2]
source: [SRC-15#p7, SRC-15#p19, SRC-16#p21, SRC-18#p25, SRC-24#p12]
hash: f844ad09eab7
pins: [definition@0.4.4]
refs: [F-PRT-1, UC-1]
---

G1: A member cuts a part into pieces that can be printed and put together again accurately.
C1: A body can be split on a plane or a face into two bodies (Must, P3-2).
C2: The split can add alignment pins, dovetails or screw bosses, with a clearance from the printer (Must, P3-2).
C3: Several bodies that belong together, such as a skin and its liner, can be split in one action.
AC1: Splitting the toaster body on its middle plane with 3 alignment pins and M2 screw bosses gives two halves, each with its skin and liner, three pins and two bosses (UC-1) (SRC-24#p12, step 11).
AC2: The two halves together have the same volume as the body before the split, apart from the pins, the bosses and their clearance (UC-1).
AC3: A pin enters its hole with the chosen clearance all round (UC-1).
AC4: Moving the split plane or changing the number of pins afterwards updates both pieces (UC-1).
AC5: A plane that misses the body turns the preview red with that reason, and OK stays off (UC-1).
AC6: Pins or bosses with less than 1.2 mm of material round them turn the preview red, each one is named, and OK stays off (UC-1).
AC7: Splitting on a flat face of the body, and on an origin plane with an offset, both work (UC-1).
AC8: Pins default to Ø4 × 5 mm; dovetails have 15° sides; the clearance is printer.slip unless the member gives another (UC-1).
N1: Checking each piece against the print bed is F-PRT-1.
