---
id: TC-4
title: First run and accepting
verifies: [C5, C6, C7, C8]
---

**Given** no baseline for `S7.01` on Linux, and the output folder of a run whose state checks passed.
**When** the step runs, then the accept command runs on that folder, then the step runs again; and the command is tried on a step whose state checks failed.
**Then** the first run passes and lists `S7.01 not accepted`; the command writes `tests/acceptance/baselines/linux/S7.01.png`; the second run compares and passes; the last command exits with an error and writes nothing; the README contains the accept command.
