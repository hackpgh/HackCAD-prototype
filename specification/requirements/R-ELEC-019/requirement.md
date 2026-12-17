---
id: R-ELEC-019
title: "Auto-placement spike: evidence before auto layout"
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 19
source: [F-ELEC-4.C10, F-ELEC-4.AC10, SRC-15#p62, SRC-28#p13, SRC-29#p10]
requires: [R-ELEC-012, R-ELEC-017, R-ELEC-018]
constrained_by: [A-ELEC-2, A-TEST-1]
hash: e05327c68a24
pins: [specification@0.10.28]
---

C1: The spike build of A-ELEC-2 MUST run without a user interface on two stored boards: the night light (70 × 50 mm, single-sided, 10 connections) and the handheld controller (220 × 88 mm, its controls fixed in place, 22 connections).
C2: The spike build MUST compare at least two placement methods, one of which keeps the breadboard arrangement as it is and one of which starts from it and improves it, each with the seeds 1 to 10.
C3: The spike build MUST record for every run the total airwire length, the number of airwire crossings, the connections that Route assist then completes net by net without jumpers, the jumpers needed for the rest, part overlaps, moved fixed parts, and the run time.
C4: The spike build MUST write these results as a CSV file that a second run on the same machine reproduces exactly, apart from run time.
C5: A-TEST-1 MUST judge the methods by these targets: on the night light at least 9 of 10 connections without a jumper and at most 1 jumper in 8 of 10 seeds; on both boards 0 overlaps, 0 moved fixed parts and at most 2 s per placement.
C6: The result note on the issue MUST state for each target whether it was met, the method and weights chosen for R-ELEC-040, pictures of the best and worst board, and, if no method meets the targets, that auto layout starts with the unimproved breadboard arrangement.
C7: The spike MUST end after three working days with whatever results exist, and its code stays out of the shipped app unless R-ELEC-040 takes it over with its own tests.
V1: The note holds a filled table for both boards and all targets, and names one decision.
