---
id: R-LIB-015
title: Repeat an inserted part together with its holes
status: active
version: 0.2.0
rev: 0
page: REQ.LIB
slot: reqs
order: 15
requires: [R-LIB-006, R-FEAT-018]
source: [F-LIB-2.AC3, F-LIB-2.AC4, F-LIB-2.C6]
constrained_by: [A-EVAL-1, A-LIB-1, A-DOC-1]
hash: b13475d0907f
pins: [specification@0.10.27]
---

C1: A-EVAL-1 MUST repeat the footprint cut at every copy when an inserted part is patterned or mirrored.
C2: A-EVAL-1 MUST cut each copy into the host body it touches, also when that is not the host of the original.
C3: A-LIB-1 MUST count every copy in the parts list.
C4: A-EVAL-1 MUST add, move and remove cuts when count or spacing changes, and leave out those of copies that are switched off.
V1: Wheels on a carriage and magnets under a bin are repeated and counted.
