---
id: A-TEST-1.CR-1
target: A-TEST-1
kind: correction
version: 0.10.1
date: 2026-12-15
issue: "#168"
summary: "audit (#168): items brought in line with what is built; R-VIEW-015 gains C11 (size of the row, F-VIEW-1.AC13) and TC-3, R-SKT-012 TC-8 for C8"
from: 432a081950e0
to: e0bac37e46c5
---

## Clauses

@ P1 edit
~ provides: step scripts — one test per tutorial step, named after the tutorial and step{+ (so far the tutorials S2, S7 and S8 and a sample)+}
@ P4 edit
~ provides: capture and compare — window pictures with the viewport included, baselines per operating system, [-and -]a difference [-picture-]{+picture, and `tools/baselines.py` to accept them+}
@ P5 edit
~ provides: benchmark [-runner-]{+runner,+} and [-comparison-]{+`tools/benchmarks.py` to compare medians+} with [-the-]{+recorded+} [-previous version-]{+baselines+}
@ P6 insert after P5
+ provides: screen checks — every built screen is compared with the clauses of its design (`tests/shell/screens`, `tools/screen_clauses.py`), and the shell tests drive single widgets with real events

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -5 +5,3 @@
 Geometry is not judged by eye: core tests (GoogleTest) compare volumes, areas and counts with expected numbers, and exported files are read back and measured. Benchmarks watch the time budgets.
+
+**As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build.
```
