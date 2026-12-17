---
id: R-MACH-011
title: Machining allowance and core check
status: active
version: 0.2.0
rev: 0
page: REQ.MACH
slot: reqs
order: 11
source: [F-MACH-5.C4, F-MACH-5.C6, F-MACH-5.AC4, F-MACH-5.AC6]
constrained_by: [A-EVAL-1, A-UI-1]
design: [SCR-MACH-05.E5, SCR-MACH-05.E7, SCR-MACH-05.I2]
requires: [R-MACH-007]
hash: af9ff67637eb
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST offset every face marked as machined outwards by the allowance, 2 mm by default, on the pattern and the as-cast body; a bore becomes smaller by twice the allowance.
C2: A-EVAL-1 MUST fill holes along the pull direction with a diameter under 12 mm by default, and let the member change the limit or keep single holes.
C3: A-EVAL-1 MUST fill a hole that the allowance would close.
C4: A-EVAL-1 MUST find every hole whose axis is more than 5° from the pull direction, and set it to Drill after casting when its diameter is under 20 mm, and to Sand core otherwise.
C5: A-EVAL-1 MUST fill holes set to Drill after casting on the pattern and the as-cast body and list them for machining with those filled by C2 and C3, and fill holes set to Sand core on the pattern only, listing them as "needs a sand core".
C6: A-UI-1 MUST list the marked faces with one allowance for all and a way to set single ones, and the found holes with both choices and "A core is extra work; a small hole is quicker to drill".
C7: A-EVAL-1 MUST accept allowances from 0 to 10 mm.
V1: On the side plate the bore goes from 22 to 18 mm, small holes are solid, the edge hole is set to drill, and the list for machining is complete.
