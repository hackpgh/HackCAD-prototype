---
id: R-LIB-015
title: Repeat an inserted part together with its holes
status: active
version: pending
rev: 2
page: REQ.LIB
slot: reqs
order: 15
requires: [R-LIB-006, R-FEAT-018, R-FEAT-019]
source: [SRC-45, F-LIB-2.AC3, F-LIB-2.AC4, F-LIB-2.C6]
constrained_by: [A-EVAL-1, A-LIB-1, A-DOC-1]
hash: 59d0ceeccf3f
pins: [specification@0.21.4]
refs: [A-DOC-1, A-EVAL-1, A-LIB-1]
---

C1: A-EVAL-1 MUST repeat the footprint cut at every copy when an inserted part is patterned or mirrored.
C2: A-EVAL-1 MUST cut each copy into the host body it touches, also when that is not the host of the original.
C3: A-LIB-1 MUST count every copy in the parts list.
C4: A-EVAL-1 MUST add, move and remove cuts when count or spacing changes, and leave out those of copies that are switched off.
C5: A-DOC-1 MUST keep the holes that a mirrored part cut into its host, and its count in the parts list, when Keep linked is switched off; they stay where they are when the original changes, and go when the copy is deleted.
C6: A-LIB-1 MUST count copies of one part, size and process on one line of the parts list when the settings that change the shape of the part itself, such as its length, have equal values, however they were written, and on separate lines when they differ; a setting that changes only what the part cuts into its host, such as how deep its screws go, MUST NOT separate them.
C7: A-LIB-1 MUST give on a line of the parts list the value of each such setting that was changed from the size.
V1: Wheels on a carriage and magnets under a bin are repeated and counted.
