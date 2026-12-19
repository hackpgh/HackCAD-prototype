---
id: A-TEST-1.CR-6
target: A-TEST-1
kind: correction
version: 0.17.1
date: 2026-12-19
issue: "#39"
summary: "as built (#39): benchmarks compared with the version before on one runner, in two runs, budgets scaled to the runner"
from: cc505ee8db62
to: 174f58a49f19
---

## Clauses

@ P5 edit
~ provides: benchmark [-runner,-]{+programs,+} and `tools/benchmarks.py` to {+build and run them for two versions and +}compare {+their +}medians[- with recorded baselines-]

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-**As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). What the tests need to know to open a screen (its states, whether it shows the model, how it opens) is one file of its own per screen in `tests/shell/screens/`, which registers it; a new screen adds that file and no line in a shared test or list. What several shell tests do alike is shared, not copied: `app_window.h` opens the main window on a new project, `dialogs.h` acts in the dialog a step opens and answers questions, so a test fails instead of waiting for one nobody expected, `waiting.h` waits for the layout, the keyboard focus and a rebuild, and `sketch_window.h` opens a window with a sketch in sketch mode; in the core tests `command_work.h` gives a document commands as a member would. The core tests of the document store are three files that share `document_work.h`: its log, its events, and its walk. The random walk of R-APP-002 TC-1 takes its changes from one file per module of the core in `tests/core/walks/`, so a new feature adds a file there and edits no shared test; `every_example_there_and_back` undoes, redoes and replays the examples of every module, so a new command goes there and back as soon as it has its example. Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build.
+**As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). What the tests need to know to open a screen (its states, whether it shows the model, how it opens) is one file of its own per screen in `tests/shell/screens/`, which registers it; a new screen adds that file and no line in a shared test or list. What several shell tests do alike is shared, not copied: `app_window.h` opens the main window on a new project, `dialogs.h` acts in the dialog a step opens and answers questions, so a test fails instead of waiting for one nobody expected, `waiting.h` waits for the layout, the keyboard focus and a rebuild, and `sketch_window.h` opens a window with a sketch in sketch mode; in the core tests `command_work.h` gives a document commands as a member would. The core tests of the document store are three files that share `document_work.h`: its log, its events, and its walk. The random walk of R-APP-002 TC-1 takes its changes from one file per module of the core in `tests/core/walks/`, so a new feature adds a file there and edits no shared test; `every_example_there_and_back` undoes, redoes and replays the examples of every module, so a new command goes there and back as soon as it has its example. Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build. The benchmark programs are in `tests/benchmarks`, one program per benchmark, and write their results through `record.h`; `tools/benchmarks.py` runs them for two versions and compares the medians (R-APP-909).
 
```
