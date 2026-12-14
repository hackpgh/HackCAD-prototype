---
id: TC-4
title: A second window is not a crash
verifies: [C6]
---

GoogleTest, core.

**Given** process A with `bracket.hackcad` open and unsaved changes.
**When** process B starts and looks for recoverable projects, before and after A is killed.
**Then** B finds none while A runs, and finds `bracket` afterwards.
