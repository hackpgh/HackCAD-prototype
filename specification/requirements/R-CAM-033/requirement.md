---
id: R-CAM-033
title: Relief roughing and finishing
status: active
version: 0.2.0
rev: 0
page: REQ.CAM
slot: reqs
order: 33
source: [F-CAM-7.C4, F-CAM-7.AC1]
constrained_by: [A-CAM-1]
design: [DLG-CAM-05.E7, SCR-CAM-02.E1]
requires: [R-CAM-031, R-CAM-020]
hash: e976c4922381
pins: [specification@0.21.4]
---

C1: A-CAM-1 MUST create a roughing operation with a flat bit that leaves 0.5 mm by default, and a finishing operation with a ball or tapered ball nose.
C2: A-CAM-1 MUST rough in layers no deeper than the depth per pass.
C3: A-CAM-1 MUST NOT cut below the surface plus the layer to be left.
C4: A-CAM-1 MUST place the finishing bit so that no part of it cuts more than 0.02 mm below the surface.
C5: A-CAM-1 MUST default the finishing stepover to 10% of the bit's diameter, accept 2% to 50%, and show the height of the ridges that it leaves.
C6: A-CAM-1 MUST refuse a finishing operation without roughing when the finishing bit would cut deeper than its cutting length or twice its diameter in one pass.
C7: A-CAM-1 MUST use a library for the 3D cutter positions only after it has been evaluated and recorded under ADR-5.
C8: A-CAM-1 MUST keep that library behind an interface of its own.
V1: The simulated relief is within 0.02 mm of the surface wherever the bit can reach, apart from the ridges shown.
