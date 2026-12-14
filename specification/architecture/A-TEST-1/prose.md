Proves that the app does what the tutorials say. Each tutorial step becomes a Qt Test script that clicks, drags and types in the real window, then asks the core whether the model is right (SRC-29#p1, SRC-29#p7). A stage is finished when its steps pass on macOS, Linux and Windows.

After each step the script captures the window. The first capture a person accepts becomes the baseline for that step and operating system, and later captures are compared with it inside a small tolerance. The tutorial pictures are drawings made before the app existed, so they are never compared (plan section 0).

Geometry is not judged by eye: core tests (GoogleTest) compare volumes, areas and counts with expected numbers, and exported files are read back and measured. Benchmarks watch the time budgets.
