---
id: TC-4
title: The summary names what failed or was skipped
verifies: [C6]
---

Python `tests/buildsystem/test_smoke_summary.py`: `test_counts_and_module_size` and `test_a_build_that_ran_nothing_says_so`.

**Given** the test report of a smoke build with passed, failed and skipped tests, the size of the module, and a report with no test in it.

**When** `tools/ci/smoke_summary.py` writes the summary.

**Then** the summary has the counts, the names of the failed and of the skipped tests and, for `wasm`, the size of the module; for a build that ran nothing it says that it ran no test.
