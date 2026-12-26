---
id: R-LIB-006
title: Cut a part's footprint into its host
status: active
version: 0.21.1
rev: 1
page: REQ.LIB
slot: reqs
order: 6
requires: [R-LIB-005, R-FEAT-016]
source: [F-LIB-2.AC1, F-LIB-2.AC2, F-LIB-2.AC3, F-LIB-2.AC7, F-LIB-2.AC8]
constrained_by: [A-LIB-1, A-EVAL-1, A-KERN-1, A-NAME-1, A-PRM-1, M-LIB-1, A-UI-1]
design: [SCR-LIB-02.E7, SCR-LIB-02.S3, SCR-LIB-02.I4]
hash: 08f45d4c9533
pins: [specification@0.20.18]
refs: [A-EVAL-1, A-LIB-1, A-UI-1]
---

C1: A-EVAL-1 MUST cut the footprint into the host as one step, "Footprint · <part>", at the part's place, when the part is joined.
C2: A-LIB-1 MUST leave out holes that the host already has at the same place with the same or a larger size, and cut the missing ones.
C3: A-EVAL-1 MUST move, resize and remove the cut with the part.
C4: A-EVAL-1 MUST size the cuts by the fits that the footprint names, using the printer's or machine's gaps.
C5: A-LIB-1 MUST ship T-track whose footprint is a slot of the track's own width and depth, with the slot's centre line as a connector and its screws' pilot holes.
C6: A-UI-1 MUST cut into the touched body only, and let the member tick others.
C7: A-EVAL-1 MUST report the cuts that meet no material, and keep the part.
V1: Motor, T-track and magnet footprints are cut and moved.
