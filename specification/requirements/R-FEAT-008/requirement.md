---
id: R-FEAT-008
title: Compute previews fast against cached results
status: active
version: 0.2.0
rev: 0
page: REQ.FEAT
slot: reqs
order: 8
requires: [R-HIST-002]
source: [F-FEAT-2.AC1, F-FEAT-2.AC5]
constrained_by: [A-EVAL-1, A-API-1, A-REND-1, ADR-6]
hash: 9738df3cd5f2
pins: [specification@0.10.28]
---

C1: A-EVAL-1 MUST evaluate only the step being set, against the cached shape before it, for a preview.
C2: A-EVAL-1 MUST return a coarse mesh for a preview (chord tolerance 0.5% of the body's diagonal, angle 20°), and never store it as the step's result.
C3: A-EVAL-1 MUST deliver a preview within 100 ms for a typical edit (a prismatic body of up to 200 faces) on the hardware floor.
C4: A-EVAL-1 MUST cancel an older preview when a newer one is requested.
C5: A-EVAL-1 MUST NOT change the document, its revision or its undo list for a preview.
C6: A-EVAL-1 MUST run a complete rebuild at full quality when the step is committed.
V1: The benchmark set is previewed on the CI runner with the hardware-floor profile.
