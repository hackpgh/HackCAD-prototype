---
id: R-APP-010
title: Type a length in any unit
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 10
source: [F-APP-1.C4, F-APP-1.AC2, SRC-16#p10]
constrained_by: [A-DOC-1]
design: [UXR-SHELL-005.C2]
requires: [R-APP-009]
hash: 58dc6bbf7da3
pins: [specification@0.10.27]
---

C1: A-DOC-1 MUST read a number followed by `mm`, `cm`, `m`, `in`, `"`, `ft` or `'`, with or without a space and in any letter case, as a length in that unit.
C2: A-DOC-1 MUST read a number without a unit in the document's unit.
C3: A-DOC-1 MUST read `3/8`, `1 3/8` and `1-3/8` as fractions and mixed numbers; `1 - 3/8`, with spaces around the minus sign, is an expression and not a mixed number.
C4: A-DOC-1 MUST accept both a point and a comma as the decimal sign when only one of them occurs once, and refuse text that uses both.
C5: A-DOC-1 MUST convert with exact factors (1 in = 25.4 mm) and store the result unrounded.
C6: A-DOC-1 MUST refuse text it cannot read with a reason that quotes the unreadable part, and leave the stored value unchanged.
V1: Typing a value as it is shown gives the same stored value whenever the shown text is exact.
