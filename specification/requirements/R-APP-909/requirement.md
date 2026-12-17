---
id: R-APP-909
title: Speed is measured on every change
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 909
source: [A-EVAL-1.K5, A-SOLV-1.K1, SRC-15#p57, SRC-15#p59, SRC-29#p7]
constrained_by: [A-TEST-1, A-BLD-1]
requires: [R-APP-904]
hash: 82ca49f660b9
pins: [specification@0.10.15]
---

C1: A-TEST-1 MUST provide `hackcad_bench` with the cases `sketch_solve_200`, `preview_extrude` and `rebuild_50`, each reporting the median of 20 runs as JSON
C2: A-BLD-1 MUST fail the build when a median is over its budget: 16 ms, 100 ms and 1000 ms, in the order of C1
C3: A-BLD-1 MUST fail the build when a case is more than 10% slower, in two runs in a row, than at the merge base with `main`, both built as release and run on the same runner
C4: A-BLD-1 MUST report a case that the earlier version does not have as new and check it only against its budget
C5: A-BLD-1 MUST show each case in the run's summary with both medians, the change in percent and the budget
V1: A version whose solver sleeps 5 ms per solve fails with the name of the case and the percentage
