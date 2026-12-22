---
id: R-APP-017
title: Error coach
status: active
version: 0.20.13
rev: 1
page: REQ.APP
slot: reqs
order: 17
source: [F-APP-4.AC2, F-APP-4.AC3, F-APP-4.C2, F-APP-2.C5, SRC-16#p6, SRC-16#p11, SRC-16#p14]
constrained_by: [A-HELP-1, A-EVAL-1, A-UI-1]
design: [SCR-HELP-03, FL-HELP-03, UXR-HELP-002]
requires: [R-APP-016]
hash: f052726e481e
pins: [specification@0.20.18]
refs: [A-HELP-1, A-UI-1]
---

C1: A-HELP-1 MUST turn every feature failure into: what failed, why in plain words with the measured values, and two ways on.
C2: A-HELP-1 MUST offer as the first fix, when the failure depends on a size, the largest value that builds, found by trying it in the evaluator and rounded down to a tidy value (0.5 mm or 1/32 in).
C3: A-HELP-1 MUST find that value within 1 s, and otherwise offer a different helpful action in the cause.
C4: A-UI-1 MUST open the coach on the failed feature without a modal dialog, and the rest of the model MUST stay usable.
C5: A-UI-1 MUST apply a fix as one undoable step.
C6: A-UI-1 MUST show the first failed feature when several fail, with the number of later ones.
C7: A-HELP-1 MUST give a general explanation, with "Edit" and "Suppress", for a failure it does not recognise, and keep the technical text under "Details".
V1: For each known failure, the offered value builds when applied.
