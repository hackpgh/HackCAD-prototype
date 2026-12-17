---
id: R-PRM-002
title: Units mix freely
status: active
version: 0.2.0
rev: 0
page: REQ.PRM
slot: reqs
order: 2
source: [F-PRM-1.C2, F-PRM-1.AC4]
constrained_by: [A-PRM-1, A-UI-1]
requires: [R-PRM-001]
design: [UXR-PARAM-002, SCR-PARAM-02.S4]
hash: 2779136c9e4f
pins: [specification@0.10.15]
---

C1: A-PRM-1 MUST accept the length units mm, cm, m, in, ", ft, ' and mil, and the angle units deg and °, after a number, with or without a space.
C2: A-PRM-1 MUST read a plain number in a length field, and a plain number added to or subtracted from a length, as a length in the project's units, and in the same way read a plain number as degrees with an angle.
C3: A-PRM-1 MUST give a length when a length is multiplied or divided by a plain number, and a plain number when a length is divided by a length.
C4: A-PRM-1 MUST refuse a result of the wrong kind for its field, such as an angle in a length field or a length in a count field, naming both kinds.
C5: A-PRM-1 MUST keep the physical size of every value when the project's units are changed: each formula keeps the unit in which its plain numbers were typed, and a plain-number parameter that is used by itself as a length is from then on a length in that unit.
C6: A-UI-1 MUST show the unit beside a stored plain number when it differs from the project's present unit.
C7: A-UI-1 MUST show results in the project's format: inches as fractions to 1/32, inches to three decimals, or millimetres to two decimals without trailing zeros, and the other unit system on hover.
V1: Mixed formulas are evaluated in a millimetre and in an inch project, and a project is switched from one to the other.
