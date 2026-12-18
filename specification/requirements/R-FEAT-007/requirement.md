---
id: R-FEAT-007
title: Blend two or more profiles with a loft
status: active
version: 0.12.4
rev: 1
page: REQ.FEAT
slot: reqs
order: 7
requires: [R-FEAT-002]
source: [F-FEAT-1.AC7, F-FEAT-1.AC8]
constrained_by: [A-KERN-1, A-EVAL-1, A-UI-1]
design: [SCR-MODEL-13.E1, SCR-MODEL-13.E8, SCR-MODEL-13.S4, SCR-MODEL-13.A1]
hash: 4b981869afd9
pins: [specification@0.10.28]
refs: [A-EVAL-1, A-UI-1, R-FEAT-002]
---

C1: A-EVAL-1 MUST loft two or more closed profiles, in the order given, into one closed solid that contains each profile exactly.
C2: A-EVAL-1 MUST match the start points of the profiles so that the sum of the distances between matching points is smallest.
C3: A-EVAL-1 MUST follow guide curves that touch every profile.
C4: A-EVAL-1 MUST return an error when two neighbouring profiles lie in one plane, when a guide misses a profile, and when the result crosses itself.
C5: A-UI-1 MUST list the profiles in order and let the member reorder them without the pointer.
C6: A-EVAL-1 MUST support the four operations with the rules of R-FEAT-002.
V1: A round-to-square adapter is measured at its ends and checked for being closed.
