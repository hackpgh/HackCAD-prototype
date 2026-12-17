---
id: R-FEAT-033
title: Close an opening with a light diffuser
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 33
requires: [R-FEAT-009]
source: [F-FEAT-12.AC2, F-FEAT-12.C4]
constrained_by: [A-EVAL-1, A-KERN-1, A-UI-1, M-BODY-1]
design: [SCR-MODEL-15.E4, SCR-MODEL-15.S4]
hash: 6eeac09702b3
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST make a new body that fills the picked closed opening, smaller by the inset all round, with the given thickness measured from the outer surface inwards.
C2: A-EVAL-1 MUST follow the surface around the opening, flat or curved, and every change of the opening.
C3: A-EVAL-1 MUST give the body the chosen translucent material, "Translucent white" by default, and its own name "Diffuser".
C4: A-EVAL-1 MUST return an error when the picked edge does not belong to a closed opening, or the inset leaves nothing.
C5: A-UI-1 MUST preset 1.2 mm thickness and 0.2 mm inset.
V1: The toaster's oval window is filled and measured.
