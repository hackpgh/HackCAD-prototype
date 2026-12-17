---
id: R-APP-908.CR-1
target: R-APP-908
kind: correction
version: 0.10.15
date: 2026-12-16
issue: "#178"
summary: "as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built"
from: 09f4037efb69
to: faa415127c36
---

## Clauses

@ C6 insert after C5
+ A-BLD-1 MUST name in the job summary, for each smoke build, the tests that failed or were skipped, and say so when a build ran no test.

## Files

```diff
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,13 @@
+---
+id: TC-4
+title: The summary names what failed or was skipped
+verifies: [C6]
+---
+
+Python `tests/buildsystem/test_smoke_summary.py`: `test_counts_and_module_size` and `test_a_build_that_ran_nothing_says_so`.
+
+**Given** the test report of a smoke build with passed, failed and skipped tests, the size of the module, and a report with no test in it.
+
+**When** `tools/ci/smoke_summary.py` writes the summary.
+
+**Then** the summary has the counts, the names of the failed and of the skipped tests and, for `wasm`, the size of the module; for a build that ran nothing it says that it ran no test.
--- a/prose.md
+++ b/prose.md
@@ -5 +5,5 @@
 **Verification.** CI produces both builds and runs the tests on both; a small Swift program calls the C interface from the framework.
+
+**As built** (#158). Under Node the `wasm` build cannot start a second program, so three tests, `session.a_second_window_is_not_a_crash`, `session.killed_at_a_random_moment` and `files.a_killed_save_harms_nothing`, are skipped there and named in the summary; C3 is met for the others. Whether C3 may except them is not decided. Two tests fail under Node on a Mac only, since macOS answers the deletion of a folder differently from Linux; GitHub has not run the job yet. The requirement stays partial.
+
+- TC-4 (Python): The summary names what failed or was skipped.
```
