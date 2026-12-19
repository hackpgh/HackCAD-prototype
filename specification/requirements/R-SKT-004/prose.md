**Requirement.** Dragging in a sketch with 200 entities takes less than 16 ms per step, so it keeps up with a 60 fps screen. This holds on the slowest supported computer: 8 GB of memory, integrated graphics, about five years old. It is measured as the 95th percentile of the steps (the percentile is assumed; the source says "under 16 ms"). A benchmark runs in CI, and a change that makes it more than 10% slower fails the build.

**Rationale.** SRC-15's performance table sets the 16 ms, and SRC-29 sets the 10% rule. A sketch that lags behind the mouse feels broken to a newcomer.

**Verification.** The benchmark prints its median and 95th percentile and compares them with the budget; CI compares the median with that of the version before on the same machine (R-APP-909).

- TC-1 (GoogleTest): Solve time for 200 entities.
- TC-2 (Python unittest): A slower solver fails CI.
- TC-M1 (manual): Dragging feels immediate on the floor hardware.
