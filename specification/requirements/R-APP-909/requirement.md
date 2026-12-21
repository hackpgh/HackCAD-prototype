---
id: R-APP-909
title: Speed is measured on every change
status: active
version: 0.17.1
rev: 1
page: REQ.APP
slot: reqs
order: 909
source: [A-EVAL-1.K5, A-SOLV-1.K1, SRC-15#p57, SRC-15#p59, SRC-29#p7]
constrained_by: [A-TEST-1, A-BLD-1]
requires: [R-APP-904]
hash: 7779cd7854da
pins: [specification@0.19.16]
refs: [A-BLD-1, A-TEST-1]
---

C1: A-TEST-1 MUST provide the benchmark programs `sketch_benchmark`, `preview_benchmark` and `rebuild_benchmark` with the cases `sketch_drag_200`, `preview_extrude_200` and `rebuild_50`, each writing its median, its 95th percentile and its budget as JSON
C2: A-BLD-1 MUST fail the build when a median is over its budget, in two runs in a row: 16 ms, 100 ms and 1000 ms in the order of C1, each multiplied by how much slower the runner is than the computer the budgets were measured on
C3: A-BLD-1 MUST fail the build when a case is more than 10% slower, in two runs in a row, than the version before — the merge base with `main`, or for a push to `main` the commit before it — both built optimised and run on the same runner
C4: A-BLD-1 MUST report a case that the earlier version does not have as new and check it only against its budget
C5: A-BLD-1 MUST show each case in the run's summary with both medians, the change in percent, the budget and the verdict
V1: A version whose solver sleeps 5 ms per solve fails with the name of the case and the percentage
