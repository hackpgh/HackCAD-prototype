---
id: TC-1
title: The app measures its own start
verifies: [C2]
---

**Given** a built app on a CI machine (Qt Test).
**When** it is started with `--measure-startup`.
**Then** it exits with 0 and prints JSON with `window_shown`, `core_ready` and `first_frame`, each greater than 0, with `first_frame` not before the other two.
