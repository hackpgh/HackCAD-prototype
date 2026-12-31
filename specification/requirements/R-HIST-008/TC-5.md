---
id: TC-5
title: Typing at once
verifies: [C10]
---

Framework: Qt Test, `viewport_step_edit_test` and `viewport_shell_test`, in a wide and a narrow window.

**Given** a part with one step of each tool.

**When** each step is opened with a double-click; and Shell is started and a face picked.

**Then** the keyboard is in the first field of the panel, and a typed number goes there.
