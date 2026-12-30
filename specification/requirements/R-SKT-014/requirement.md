---
id: R-SKT-014
title: Mirrored and patterned shapes follow the original
status: active
version: 0.21.4
rev: 3
page: REQ.SKT
slot: reqs
order: 14
source: [F-SKT-2.C2, F-SKT-2.AC4, F-SKT-2.AC7]
constrained_by: [A-DOC-1, A-SOLV-1, A-UI-1]
requires: [R-SKT-008]
design: [SCR-SKETCH-01.E1, SCR-SKETCH-01.I24, SCR-SKETCH-02.E10]
hash: ca7d89c916af
pins: [specification@0.21.3]
refs: [A-DOC-1, A-SOLV-1, A-UI-1]
---

C1: A-SOLV-1 MUST create a mirror image of the selected items across a picked line, tied to the originals by symmetric constraints.
C2: A-SOLV-1 MUST create a linear pattern from a direction, a count and a spacing, and optionally a second direction with its own count and spacing.
C3: A-SOLV-1 MUST create a circular pattern from a centre, a count and a total angle, spaced evenly, with 360° as the starting value.
C4: A-SOLV-1 MUST count the original in the pattern's count, accept counts from 1 to 1000, and refuse a pattern with more than 1000 places or with copies of more than 10 000 lines and curves together.
C5: A-SOLV-1 MUST update every copy when the original changes.
C6: A-SOLV-1 MUST NOT report copies as free when the original is fully defined.
C7: A-UI-1 MUST show the count on the pattern as "× n" and accept a parameter for the count and the spacing.
C8: A-DOC-1 MUST turn a single copy into independent geometry on Break link, and leave the other copies linked.
C9: A-SOLV-1 MUST use a point that lies on the mirror line for both sides, and leave out what is its own mirror image.
V1: The original is edited and the copies' coordinates are compared with the exact reflection or step.
