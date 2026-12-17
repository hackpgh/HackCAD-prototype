---
id: R-APP-009
title: Project units and how values are shown
status: active
version: 0.4.4
rev: 1
page: REQ.APP
slot: reqs
order: 9
source: [F-APP-1.AC2, F-APP-1.C3, SRC-16#p10, SRC-15#p5]
constrained_by: [A-DOC-1, M-DOC-1, A-UI-1]
design: [UXR-SHELL-005, SCR-SHELL-04.E2]
requires: [R-APP-001]
hash: 83ff84fa580e
refs: [A-DOC-1, A-UI-1]
pins: [specification@0.10.28]
---

C1: A-DOC-1 MUST store one display unit per document (millimetres, inches as fractions, or inches as decimals) and MUST NOT change any stored length when it changes.
C2: A-DOC-1 MUST format inches as fractions to the nearest 1/32 in lowest terms, such as `1 3/8`, and decimal inches to 3 places.
C3: A-DOC-1 MUST format millimetres to at most 2 places, or 3 in a machining project, without trailing zeros.
C4: A-DOC-1 MUST mark a value as rounded when the shown text is not exact, and MUST NOT write a rounded value back to the document.
C5: A-UI-1 MUST show a length in the other unit system when the pointer rests on it.
C6: A-UI-1 MUST let the member change the display unit from the status bar, as one undoable step.
V1: Switching units back and forth leaves the document text unchanged except for the unit.
