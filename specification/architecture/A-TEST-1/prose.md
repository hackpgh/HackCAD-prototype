Proves that the app does what the tutorials say. Each tutorial step becomes a Qt Test script that clicks, drags and types in the real window, then asks the core whether the model is right (SRC-29#p1, SRC-29#p7). A stage is finished when its steps pass on macOS, Linux and Windows.

After each step the script captures the window. The first capture a person accepts becomes the baseline for that step and operating system, and later captures are compared with it inside a small tolerance. The tutorial pictures are drawings made before the app existed, so they are never compared (plan section 0).

Geometry is not judged by eye: core tests (GoogleTest) compare volumes, areas and counts with expected numbers, and exported files are read back and measured. Benchmarks watch the time budgets.

**As built.** The harness is `tests/acceptance` (driver, steps, pictures and the tutorial scripts); baselines are in `tests/acceptance/baselines/<os>`, written only by `tools/baselines.py`. Apart from the tutorials, the Qt Test programs of `tests/shell` open single screens and widgets, and `screens_test` checks each built screen against the element clauses of its design (R-APP-915). Core tests use GoogleTest; build and tool scripts are tested in `tests/buildsystem`. Coverage and comment reports (`tools/coverage_report.py`, `tools/comment_report.py`) are run on request and never fail a build.
