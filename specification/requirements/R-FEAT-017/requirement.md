---
id: R-FEAT-017
title: Show or model threads
status: active
version: 0.14.3
rev: 1
page: REQ.FEAT
slot: reqs
order: 17
requires: [R-FEAT-016]
source: [F-FEAT-5.AC3]
constrained_by: [A-EVAL-1, A-KERN-1, A-REND-1, A-LIB-1, A-PROF-1, M-FEAT-1, A-UI-1]
design: [SCR-MODEL-08.E6, SCR-MODEL-08.S4]
hash: 8e72ea32bbfe
pins: [specification@0.20.18]
refs: [A-EVAL-1, A-REND-1, A-UI-1]
---

C1: A-EVAL-1 MUST record a thread (standard, size, pitch, depth, hand) on a tapped hole or a round shaft without changing the solid when it is Shown only, which is the default.
C2: A-REND-1 MUST draw a thread that is Shown only as a texture over its depth, and A-EVAL-1 MUST supply its data to drawings and toolpaths.
C3: A-EVAL-1 MUST cut the real 60° helical profile when the thread is Modelled, widened on both flanks by half the printer's clearance value.
C4: A-EVAL-1 MUST keep a modelled thread closed and valid for pitches from 0.4 to 4 mm and lengths up to 20 turns.
C5: A-UI-1 MUST warn in amber when the pitch of a Modelled thread is less than twice the printer's nozzle width, and suggest a heat-set insert; A-EVAL-1 MUST mark the step with that warning, so that the ghost and the history show it, and still build it.
V1: An M8 thread is modelled, checked for closedness, and its pitch measured.
