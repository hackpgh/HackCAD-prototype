---
id: R-LIB-002
title: Find parts in the Library rail
status: active
version: pending
rev: 3
page: REQ.LIB
slot: reqs
order: 2
requires: [R-LIB-001]
source: [F-LIB-1.AC1, F-LIB-1.AC7, F-LIB-1.C3, F-LIB-1.C4]
constrained_by: [A-LIB-1, A-UI-1, A-PROF-1]
design: [SCR-LIB-01.E1, SCR-LIB-01.E2, SCR-LIB-01.E3, SCR-LIB-01.E4, SCR-LIB-01.E5, SCR-LIB-01.S1, SCR-LIB-01.S3, SCR-LIB-01.I1, SCR-LIB-01.I2, SCR-LIB-01.A1, UXR-LIB-001]
hash: f2876ae588d7
pins: [specification@0.12.6]
refs: [A-LIB-1, A-UI-1]
---

C1: A-UI-1 MUST show the shelves named by the project type and the active tool sets, in their order, and "All shelves" at the end.
C2: A-LIB-1 MUST search name, sizes, tags and standard of all parts on all shelves, without regard to case, spaces or hyphens, and require every typed word.
C3: A-LIB-1 MUST order results by exact name, then beginning of a name, then other matches, and within each by parts on the shown shelves first.
C4: A-LIB-1 MUST return the results within 50 ms for a library of 5,000 parts.
C5: A-UI-1 MUST show picture, name and shelf of each result, and on its details the sizes, the open settings, the source, and "Check against the maker's datasheet before you cut."
C6: A-UI-1 MUST show for an empty result "No match for '<text>' · Show all shelves · Import STEP · Reference box".
C7: A-LIB-1 MUST supply the whole built-in library without a network connection.
V1: A script searches for the names of the tutorial parts in every project type.
