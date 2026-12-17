---
id: R-MACH-008
title: Shrink from a sourced list
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 8
source: [F-MACH-5.C5, F-MACH-5.AC5]
constrained_by: [A-EVAL-1, A-LIB-1, A-UI-1]
design: [SCR-MACH-05.E6, SCR-MACH-05.S3]
requires: [R-MACH-007]
hash: d775cca609aa
pins: [specification@0.10.28]
---

C1: A-LIB-1 MUST hold casting metals with a linear shrink in percent and its source, ship A356 aluminium with 1.3 %, and refuse an entry that has a value without a source.
C2: A-LIB-1 MUST let the space store its own measured value for a metal, with a date, which is used before the shipped one.
C3: A-EVAL-1 MUST enlarge the pattern by the factor 1 + shrink/100 in all directions about the centre of the parting face, so that the parting face stays in its plane.
C4: A-UI-1 MUST show the value with its source, "A356: 1.3 %", or "measured here" with its date.
C5: A-EVAL-1 MUST accept 0 to 5 % and refuse other values.
C6: A-UI-1 MUST ask for a value when the metal has none.
V1: A 200 mm length becomes 202.6 mm, the parting face does not move, and the space's value wins.
