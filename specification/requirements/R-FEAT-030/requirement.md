---
id: R-FEAT-030
title: Join two bodies with snap fits
status: active
version: 0.20.17
rev: 1
page: REQ.FEAT
slot: reqs
order: 30
requires: [R-FEAT-023]
source: [F-FEAT-12.AC3, F-FEAT-12.C1, F-FEAT-12.C6]
constrained_by: [A-EVAL-1, A-KERN-1, A-PRM-1, A-PROF-1, A-UI-1]
design: [SCR-MODEL-15.E1, SCR-MODEL-15.E5, SCR-MODEL-15.E6, SCR-MODEL-15.I1, SCR-MODEL-15.I2]
hash: 618085fdc2fe
pins: [specification@0.20.9]
refs: [A-EVAL-1]
---

C1: A-EVAL-1 MUST add the given number of cantilever hooks to one body and matching catches to the other, along the edge they share.
C2: A-EVAL-1 MUST keep the clearance, printer.slip by default, between hook and catch when closed, except on the holding face, where they touch.
C3: A-EVAL-1 MUST derive the hook's length from its thickness and overlap so that the bending strain, 1.5 × thickness × overlap ÷ length², is at most the step's strain, 2% by default; a material profile does not set it yet.
C4: A-EVAL-1 MUST return an error when the length needed does not fit into the body, and name the overlap that would fit; the error is on the body with the catch, and the body with the hooks waits for it.
C5: A-EVAL-1 MUST keep hooks and catches opposite each other when the number, the width or either body changes.
V1: A box and lid are closed on the model, and gaps and strain are checked.
