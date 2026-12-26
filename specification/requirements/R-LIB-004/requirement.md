---
id: R-LIB-004
title: Insert a part as Reference, Part or Footprint
status: active
version: pending
rev: 1
page: REQ.LIB
slot: reqs
order: 4
requires: [R-LIB-001]
source: [F-LIB-2.AC5, F-LIB-2.C1, F-LIB-1.AC2]
constrained_by: [A-LIB-1, A-DOC-1, A-UI-1, A-PRM-1, M-LIB-1]
design: [SCR-LIB-02.E1, SCR-LIB-02.E2, SCR-LIB-02.E3, SCR-LIB-02.S4, SCR-LIB-02.I1, SCR-LIB-02.I3, UXR-LIB-002.C2]
hash: 85aca24637d1
pins: [specification@0.21.1]
refs: [A-DOC-1, A-LIB-1, A-PRM-1, A-UI-1, R-FAB-002]
---

C1: A-DOC-1 MUST insert a library part with its size, its settings (numbers or expressions) and one of the modes Reference, Part and Footprint, as one undo step.
C2: A-LIB-1 MUST mark each inserted part for the parts list and for exports by its mode: Reference in neither, Part in both, Footprint in the parts list only; a Part whose process is bought MUST stay out of exports, but for an export of that one body alone (R-FAB-002.C1).
C3: A-DOC-1 MUST add or remove the cut in the host and the marks of C2 when the mode is changed later, in one undo step.
C4: A-LIB-1 MUST preset the mode the part names, or else Footprint for parts with a footprint and Part for others.
C5: A-PRM-1 MUST rebuild the part when a parameter in its settings changes, and refuse a change of a locked setting.
C6: A-UI-1 MUST explain the chosen mode in one line that says whether the part is in the parts list and in exports.
V1: One motor is inserted three times, once in each mode, and the lists are compared.
