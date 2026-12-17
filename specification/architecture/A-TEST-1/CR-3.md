---
id: A-TEST-1.CR-3
target: A-TEST-1
kind: revision
version: 0.10.16
date: 2026-12-16
issue: "#184"
summary: "as built (#184): what several tests do alike is shared in test fixtures (app window, dialogs, waiting, sketch window, command work) instead of copied"
from: ee23d071060b
to: c2226496f935
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-**As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). What the tests need to know to open a screen (its states, whether it shows the model, how it opens) is one file of its own per screen in `tests/shell/screens/`, which registers it; a new screen adds that file and no line in a shared test or list. Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build.
+**As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). What the tests need to know to open a screen (its states, whether it shows the model, how it opens) is one file of its own per screen in `tests/shell/screens/`, which registers it; a new screen adds that file and no line in a shared test or list. What several shell tests do alike is shared, not copied: `app_window.h` opens the main window on a new project, `dialogs.h` acts in the dialog a step opens and answers questions, so a test fails instead of waiting for one nobody expected, `waiting.h` waits for the layout, the keyboard focus and a rebuild, and `sketch_window.h` opens a window with a sketch in sketch mode; in the core tests `command_work.h` gives a document commands as a member would. Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build.
```
