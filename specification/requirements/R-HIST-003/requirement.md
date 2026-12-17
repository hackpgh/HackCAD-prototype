---
id: R-HIST-003
title: Contain failures and keep the last good model
status: active
version: 0.10.11
rev: 1
page: REQ.HIST
slot: reqs
order: 3
requires: [R-HIST-001]
source: [F-HIST-2.AC4, F-HIST-2.AC7, F-HIST-1.AC5]
constrained_by: [A-EVAL-1, A-KERN-1, M-FEAT-1, M-PART-1, A-UI-1]
design: [SCR-MODEL-01.E5, SCR-MODEL-01.S3, SCR-MODEL-02.S3, SCR-MODEL-02.S4]
hash: 6f42a031669e
pins: [specification@0.10.15]
refs: [A-EVAL-1, A-KERN-1, A-UI-1]
---

C1: A-EVAL-1 MUST give every step one state: built, check, failed, not built or suppressed.
C2: A-KERN-1 MUST turn every kernel exception and every result that is empty or not a valid closed solid into an error value with a code, the measured values and the references involved.
C3: A-KERN-1 MUST retry a failed boolean, fillet or shell with a tolerance of 1e-5 mm and then 1e-4 mm before it reports an error.
C4: A-EVAL-1 MUST set a step with an error to failed and every later step of the same body that is not suppressed to not built, without evaluating them.
C5: A-EVAL-1 MUST evaluate bodies that do not use the failed body as usual, and keep the last good shape of bodies that do, marking them as not up to date.
C6: A-EVAL-1 MUST keep the last shape of the body that was built to the end, and supply it for display while any step is failed.
C7: A-EVAL-1 MUST report a body with a failed step as not up to date, naming the first failed step, to every reader of its shape.
C8: A-EVAL-1 MUST NOT change, remove or reorder anything in the document because of a failure.
C9: A-UI-1 MUST show the banner "Showing the last good model" while a body of the project is not up to date and has a last good shape.
C10: A-UI-1 MUST show with the failed step its reason and what a member can do about it, in plain words.
C11: A-EVAL-1 MUST report the tolerance with which a step was built when it is not the standard one.
V1: A fault-injection test makes each step of a ten-step part fail in turn.
