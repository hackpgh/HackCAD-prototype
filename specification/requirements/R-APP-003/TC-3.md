---
id: TC-3
title: Misuse gives errors, not crashes
verifies: [C3, C5]
---

GoogleTest, core, under AddressSanitizer.

**Given** one open and one closed document handle.
**When** execute is called with a null handle, the closed handle, null text, the text `{"type":`, and a command whose kernel operation throws.
**Then** each call returns an error status, `hc_last_error` gives a non-empty text, the process keeps running, and the open document still executes a valid command.
