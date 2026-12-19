---
id: R-APP-909.CR-1
target: R-APP-909
kind: correction
version: 0.17.1
date: 2026-12-19
issue: "#39"
summary: "as built (#39): benchmarks compared with the version before on one runner, in two runs, budgets scaled to the runner"
from: 82ca49f660b9
to: 7779cd7854da
---

## Clauses

@ C1 edit
~ A-TEST-1 MUST provide [-`hackcad_bench`-]{+the benchmark programs `sketch_benchmark`, `preview_benchmark` and `rebuild_benchmark`+} with the cases [-`sketch_solve_200`,-]{+`sketch_drag_200`,+} [-`preview_extrude`-]{+`preview_extrude_200`+} and `rebuild_50`, each [-reporting-]{+writing+} [-the-]{+its+} [-median-]{+median,+} [-of-]{+its+} [-20-]{+95th+} [-runs-]{+percentile and its budget+} as JSON
@ C2 edit
~ A-BLD-1 MUST fail the build when a median is over its [-budget:-]{+budget, in two runs in a row:+} 16 ms, 100 ms and 1000 [-ms,-]{+ms+} in the order of [-C1-]{+C1, each multiplied by how much slower the runner is than the computer the budgets were measured on+}
@ C3 edit
~ A-BLD-1 MUST fail the build when a case is more than 10% slower, in two runs in a row, than [-at-]{+the version before —+} the merge base with `main`, {+or for a push to `main` the commit before it — +}both built [-as release-]{+optimised+} and run on the same runner
@ C5 edit
~ A-BLD-1 MUST show each case in the run's summary with both medians, the change in [-percent-]{+percent, the budget+} and the [-budget-]{+verdict+}

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -6,4 +6,6 @@
 
-**Given** result files with `sketch_solve_200` at 10.0 ms before, and after at 10.9 ms, at 11.2 ms, and at 17 ms; and a case that exists only after, at 50 ms with a budget of 100 ms.
-**When** `tools/bench_compare.py` compares them with a limit of 10%.
-**Then** 10.9 passes, 11.2 fails with `+12%`, 17 fails as over budget, and the last case is listed as new and passes.
+Framework: Python unittest, as the build test `build.benchmarks`.
+
+**Given** result files with `sketch_drag_200` at 10.0 ms before, and after at 10.9 ms, at 11.2 ms, and at 17 ms with a budget of 16 ms; and a case that exists only after, at 50 ms with a budget of 100 ms.
+**When** `tools/benchmarks.py compare` compares them with a limit of 10%.
+**Then** 10.9 passes, 11.2 fails with `+12%`, 17 fails as over its budget, and the last case is listed as new and passes. Run through `measure()` with stand-in programs, a case slower in the first run only passes, one slower in both fails with both changes, one over its budget in both fails, the second run is made only when the first fails, and a program the old version lacks makes its cases new.
--- a/TC-2.md
+++ b/TC-2.md
@@ -6,4 +6,6 @@
 
-**Given** the release build.
-**When** `hackcad_bench --json out.json` runs.
-**Then** the file has three cases with 20 samples each; the sketch has 200 entities and is fully solved, the preview returns a mesh of the edited extrude, and the rebuilt part has 50 features, all ok.
+Framework: GoogleTest, the programs `sketch_benchmark`, `preview_benchmark` and `rebuild_benchmark`.
+
+**Given** an optimised build.
+**When** the three programs run.
+**Then** `build/<preset>/benchmarks` has `sketch_drag_200.json`, `preview_extrude_200.json` and `rebuild_50.json` (and `rebuild_50_first_step.json`, `rebuild_50_last_step.json` without a budget), each with `median_ms`, `p95_ms` and `budget_ms`; the sketch has 200 entities and 320 constraints and every drag step is solved, every preview returns a mesh of the extrude on a body of at least 200 faces, and the rebuilt part has 50 steps, all up to date. A build with sanitizers or without optimisation writes no result.
--- a/TC-3.md
+++ b/TC-3.md
@@ -6,4 +6,4 @@
 
-**Given** a trial branch that adds a 5 ms sleep to each sketch solve.
-**When** it is pushed.
-**Then** the benchmark job fails for `sketch_solve_200` after a second run confirms it, and the summary table shows both medians, the change and the 16 ms budget.
+**Given** a trial version that adds a 5 ms sleep to each drag step of the solver.
+**When** it is pushed, or `tools/benchmarks.py run` compares its build with a build of the version before on one computer.
+**Then** the comparison fails for `sketch_drag_200` after a second run confirms it, naming the case and the percentage, and the summary table shows both medians, the change and the 16 ms budget.
--- a/prose.md
+++ b/prose.md
@@ -1,5 +1,5 @@
-**Requirement.** A benchmark program measures three things people feel: solving a sketch of 200 entities (budget 16 ms), previewing a typical extrude edit (100 ms), and rebuilding a part with 50 features (1 s). CI runs it on every push, for the new version and for the version it is compared with, one after the other on the same machine. The build fails when any result is over its budget or more than 10% slower than before. The results are kept and shown as a table.
+**Requirement.** Three benchmark programs measure what people feel: a drag step of a sketch of 200 entities (budget 16 ms), the preview of an extrude on a body of 200 faces (100 ms), and rebuilding a part with 50 steps (1 s). CI runs them on every push, for the new version and for the version it is compared with, one after the other on the same machine. The build fails when a result is over its budget or more than 10% slower than before. The results are kept and shown as a table on the page of the run.
 
-**Rationale.** These budgets are what makes dragging feel live (SRC-15#p57), and small losses add up unless someone counts them. Hosted CI machines differ from run to run, so comparing two versions on the same machine is fairer than comparing with a stored number. To calm the noise, each value is the median of 20 runs, and a slowdown must show twice. Those two rules are assumed; the budgets and the 10% come from the sources. The budgets on the slowest supported computer are checked separately before 1.0.
+**Rationale.** These budgets are what makes dragging feel live (SRC-15#p57), and small losses add up unless someone counts them. Hosted CI machines differ from run to run, so comparing two versions on the same machine is fairer than comparing with a stored number. A budget is set for a recent Mac; GitHub's machines are two to three times slower, so each budget is multiplied by how much longer a fixed piece of work takes there than on that Mac. Each value is a median of many runs (300 drag steps, 100 previews, 10 rebuilds), and a failure must show in a second run of both versions, since a shared machine is sometimes slow for a moment. Those rules are assumed; the budgets and the 10% come from the sources. The budgets on the slowest supported computer are checked separately before 1.0.
 
-**Verification.** The comparison is tested with made-up results, and a trial branch with an added delay fails.
+**Verification.** The comparison is tested with made-up results, and a trial version with an added delay fails.
```
