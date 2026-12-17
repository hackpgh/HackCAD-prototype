---
id: A-TEST-1.CR-5
target: A-TEST-1
kind: clarification
version: 0.10.28
date: 2026-12-17
issue: "#221"
summary: "as built (#221): audit of the clean-ups #179-#189, #177, #191, #217 and the known gaps #218-#220"
from: c0988297172a
to: cc505ee8db62
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,4 @@
 **As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). What the tests need to know to open a screen (its states, whether it shows the model, how it opens) is one file of its own per screen in `tests/shell/screens/`, which registers it; a new screen adds that file and no line in a shared test or list. What several shell tests do alike is shared, not copied: `app_window.h` opens the main window on a new project, `dialogs.h` acts in the dialog a step opens and answers questions, so a test fails instead of waiting for one nobody expected, `waiting.h` waits for the layout, the keyboard focus and a rebuild, and `sketch_window.h` opens a window with a sketch in sketch mode; in the core tests `command_work.h` gives a document commands as a member would. The core tests of the document store are three files that share `document_work.h`: its log, its events, and its walk. The random walk of R-APP-002 TC-1 takes its changes from one file per module of the core in `tests/core/walks/`, so a new feature adds a file there and edits no shared test; `every_example_there_and_back` undoes, redoes and replays the examples of every module, so a new command goes there and back as soon as it has its example. Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build.
+
+
+The timing tests (autosave, the conflict card, parameters) judge the bars of their requirements only in optimised builds; in builds with sanitizers, without optimisation and for WebAssembly they hold to a bar relative to what they measure (R-APP-007 TC-2), and `tests/core/timing.h` says which build it is. A test that takes minutes (`clash_wishes.all_440`, R-SKT-023 TC-5) runs only with `HACKCAD_LONG_TESTS=1`. A refactor (#225) means to check that every module that has commands has a walk of its own in `tests/core/walks/`.
```
