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
pins: [specification@0.12.7]
---

C1: A-TEST-1 MUST provide `hackcad_bench` with the cases `sketch_solve_200`, `preview_extrude` and `rebuild_50`, each reporting the median of 20 runs as JSON
C2: A-BLD-1 MUST fail the build when a median is over its budget: 16 ms, 100 ms and 1000 ms, in the order of C1
C3: A-BLD-1 MUST fail the build when a case is more than 10% slower, in two runs in a row, than at the merge base with `main`, both built as release and run on the same runner
C4: A-BLD-1 MUST report a case that the earlier version does not have as new and check it only against its budget
C5: A-BLD-1 MUST show each case in the run's summary with both medians, the change in percent and the budget
V1: A version whose solver sleeps 5 ms per solve fails with the name of the case and the percentage
<!-- file: TC-1.md -->
---
id: TC-1
title: The comparison applies both limits
verifies: [C2, C3, C4]
---

**Given** result files with `sketch_solve_200` at 10.0 ms before, and after at 10.9 ms, at 11.2 ms, and at 17 ms; and a case that exists only after, at 50 ms with a budget of 100 ms.
**When** `tools/bench_compare.py` compares them with a limit of 10%.
**Then** 10.9 passes, 11.2 fails with `+12%`, 17 fails as over budget, and the last case is listed as new and passes.
<!-- file: TC-2.md -->
---
id: TC-2
title: The three cases measure real models
verifies: [C1]
---

**Given** the release build.
**When** `hackcad_bench --json out.json` runs.
**Then** the file has three cases with 20 samples each; the sketch has 200 entities and is fully solved, the preview returns a mesh of the edited extrude, and the rebuilt part has 50 features, all ok.
<!-- file: TC-3.md -->
---
id: TC-3
title: A slow change fails in CI
verifies: [C3, C5]
---

**Given** a trial branch that adds a 5 ms sleep to each sketch solve.
**When** it is pushed.
**Then** the benchmark job fails for `sketch_solve_200` after a second run confirms it, and the summary table shows both medians, the change and the 16 ms budget.
<!-- file: prose.md -->
**Requirement.** A benchmark program measures three things people feel: solving a sketch of 200 entities (budget 16 ms), previewing a typical extrude edit (100 ms), and rebuilding a part with 50 features (1 s). CI runs it on every push, for the new version and for the version it is compared with, one after the other on the same machine. The build fails when any result is over its budget or more than 10% slower than before. The results are kept and shown as a table.

**Rationale.** These budgets are what makes dragging feel live (SRC-15#p57), and small losses add up unless someone counts them. Hosted CI machines differ from run to run, so comparing two versions on the same machine is fairer than comparing with a stored number. To calm the noise, each value is the median of 20 runs, and a slowdown must show twice. Those two rules are assumed; the budgets and the 10% come from the sources. The budgets on the slowest supported computer are checked separately before 1.0.

**Verification.** The comparison is tested with made-up results, and a trial branch with an added delay fails.
