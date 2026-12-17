---
id: R-FEAT-017
title: Show or model threads
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 17
requires: [R-FEAT-016]
source: [F-FEAT-5.AC3]
constrained_by: [A-EVAL-1, A-KERN-1, A-REND-1, A-LIB-1, A-PROF-1, M-FEAT-1, A-UI-1]
design: [SCR-MODEL-08.E6, SCR-MODEL-08.S4]
hash: 2be5472df4dc
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST record a thread (standard, size, pitch, depth, hand) on a tapped hole or a round shaft without changing the solid when it is Shown only, which is the default.
C2: A-REND-1 MUST draw a thread that is Shown only as a texture over its depth, and A-EVAL-1 MUST supply its data to drawings and toolpaths.
C3: A-EVAL-1 MUST cut the real 60° helical profile when the thread is Modelled, widened on both flanks by half the printer's clearance value.
C4: A-EVAL-1 MUST keep a modelled thread closed and valid for pitches from 0.4 to 4 mm and lengths up to 20 turns.
C5: A-UI-1 MUST warn in amber when the pitch is less than twice the printer's nozzle width, and suggest a heat-set insert.
V1: An M8 thread is modelled, checked for closedness, and its pitch measured.
