---
id: R-HIST-007
title: Test naming on a corpus of real models
status: active
version: 0.10.14
rev: 1
page: REQ.HIST
slot: reqs
order: 7
requires: [R-HIST-005]
source: [F-HIST-2.AC2]
constrained_by: [A-TEST-1, A-NAME-1, A-EVAL-1, A-BLD-1]
hash: 17a8de1bff87
pins: [specification@0.19.16]
refs: [A-BLD-1, A-TEST-1]
---

C1: A-TEST-1 MUST hold a corpus in which each tutorial model is built up to every step that the current stage supports, from code that also gives its edits.
C2: A-TEST-1 MUST store with each model a list of edits to earlier values and, for every reference, where the element must lie after the edit, stated as geometry and not as a name.
C3: A-TEST-1 MUST apply each edit, rebuild, and sort every reference into right, marked, lost or wrong, where wrong means found but in another place than stated.
C4: A-TEST-1 MUST fail when one reference in the corpus is wrong.
C5: A-TEST-1 MUST fail when fewer than 95% of the edits rebuild without a failed step.
C6: A-TEST-1 MUST report, per step type and per edit, the share of each result and the difference from the last accepted run.
C7: A-BLD-1 MUST run the corpus on macOS, Linux and Windows for every change to the core, and every naming fault that is fixed MUST add its model to the corpus.
C8: A-TEST-1 MUST contain at least 200 models for release 1.0, and at least one edit of each kind (resize, divide, merge, draw again, reorder, suppress) for every step type.
V1: A deliberately broken resolver makes the corpus fail.
