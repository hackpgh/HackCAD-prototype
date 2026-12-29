---
id: A-TEST-1.CR-7
target: A-TEST-1
kind: correction
version: pending
date: 2026-12-28
issue: "#368"
summary: "as built (#368): the tests hold on a busy computer; the autosave test judges the best of up to 24 runs, during the copy and after it on their own; the shared ways to wait and to judge a time are named"
from: 174f58a49f19
to: 836cc60f7bf3
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,5 +6,5 @@
 
-**As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). What the tests need to know to open a screen (its states, whether it shows the model, how it opens) is one file of its own per screen in `tests/shell/screens/`, which registers it; a new screen adds that file and no line in a shared test or list. What several shell tests do alike is shared, not copied: `app_window.h` opens the main window on a new project, `dialogs.h` acts in the dialog a step opens and answers questions, so a test fails instead of waiting for one nobody expected, `waiting.h` waits for the layout, the keyboard focus and a rebuild, and `sketch_window.h` opens a window with a sketch in sketch mode; in the core tests `command_work.h` gives a document commands as a member would. The core tests of the document store are three files that share `document_work.h`: its log, its events, and its walk. The random walk of R-APP-002 TC-1 takes its changes from one file per module of the core in `tests/core/walks/`, so a new feature adds a file there and edits no shared test; `every_example_there_and_back` undoes, redoes and replays the examples of every module, so a new command goes there and back as soon as it has its example. Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build. The benchmark programs are in `tests/benchmarks`, one program per benchmark, and write their results through `record.h`; `tools/benchmarks.py` runs them for two versions and compares the medians (R-APP-909).
+**As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). What the tests need to know to open a screen (its states, whether it shows the model, how it opens) is one file of its own per screen in `tests/shell/screens/`, which registers it; a new screen adds that file and no line in a shared test or list. What several shell tests do alike is shared, not copied: `app_window.h` opens the main window on a new project, `dialogs.h` acts in the dialog a step opens and answers questions, so a test fails instead of waiting for one nobody expected, `waiting.h` waits for the layout, the keyboard focus, a rebuild, the preview ghosts of a panel and a new picture of the view, and `sketch_window.h` opens a window with a sketch in sketch mode; in the core tests `command_work.h` gives a document commands as a member would. The core tests of the document store are three files that share `document_work.h`: its log, its events, and its walk. The random walk of R-APP-002 TC-1 takes its changes from one file per module of the core in `tests/core/walks/`, so a new feature adds a file there and edits no shared test; `every_example_there_and_back` undoes, redoes and replays the examples of every module, so a new command goes there and back as soon as it has its example. Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build. The benchmark programs are in `tests/benchmarks`, one program per benchmark, and write their results through `record.h`; `tools/benchmarks.py` runs them for two versions and compares the medians (R-APP-909).
 
 
-The timing tests (autosave, the conflict card, parameters) judge the bars of their requirements only in optimised builds; in builds with sanitizers, without optimisation and for WebAssembly they hold to a bar relative to what they measure (R-APP-007 TC-2), and `tests/core/timing.h` says which build it is. A test that takes minutes (`clash_wishes.all_440`, R-SKT-023 TC-5) runs only with `HACKCAD_LONG_TESTS=1`. A refactor (#225) means to check that every module that has commands has a walk of its own in `tests/core/walks/`.
+The timing tests (autosave, the conflict card, parameters) judge the bars of their requirements only in optimised builds; in builds with sanitizers, without optimisation and for WebAssembly they hold to a bar relative to what they measure (R-APP-007 TC-2), and `tests/core/timing.h` says which build it is. Tests give the same answer on a busy computer as on a quiet one (#368): a test waits for the thing it needs and not for a fixed time, and a test of speed with a tight limit judges the shortest of a few runs against the unchanged limit of its requirement (`timing::best_within`), since other programs only ever add to a time and what is too slow is so in every run. A test that takes minutes (`clash_wishes.all_440`, R-SKT-023 TC-5) runs only with `HACKCAD_LONG_TESTS=1`. A refactor (#225) means to check that every module that has commands has a walk of its own in `tests/core/walks/`.
```
