---
id: A-TEST-1.CR-2
target: A-TEST-1
kind: correction
version: 0.10.7
date: 2026-12-16
issue: 171
summary: "as built: how a screen is opened by the tests that look at all screens is registered in one file per screen (#171)"
from: e0bac37e46c5
to: ee23d071060b
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build.
+**As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). What the tests need to know to open a screen (its states, whether it shows the model, how it opens) is one file of its own per screen in `tests/shell/screens/`, which registers it; a new screen adds that file and no line in a shared test or list. Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build.
```
