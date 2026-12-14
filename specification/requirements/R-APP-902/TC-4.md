---
id: TC-4
title: The core tests need no display
verifies: [C5]
---

**Given** a Linux container without Qt, with `DISPLAY` and `WAYLAND_DISPLAY` unset.
**When** the core test program starts.
**Then** all GoogleTest cases run and the program exits with 0.
