---
id: TC-5
title: The window during a rebuild
verifies: [C11]
---

Qt Test `rebuild_test`; `hc_rebuild.closing_during_it_is_clean` does the same without a window.

**Given** a window whose rebuild is held by the test.

**When** the project is saved, another one is opened, or the window or the program is closed.

**Then** the saved file holds the newest change, the other project shows only its own bodies, and everything ends without a message and without a thread left behind.
