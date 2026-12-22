---
id: TC-1
title: The app measures its own start
verifies: [C2]
---

**Given** a built app on a CI machine (Qt Test `self_measure_test`).
**When** it is started with `--measure-startup`.
**Then** it exits with 0 and prints JSON with `process_start` (0: the other times are milliseconds since the process started), `window_shown`, `core_ready` and `first_frame`, each greater than 0, with `first_frame` not before the other two.
