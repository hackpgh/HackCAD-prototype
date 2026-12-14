---
id: TC-3
title: Read-only file and messages
verifies: [C5, C6]
---

Qt Test, shell, simulated clock.

**Given** a project opened from a read-only file.
**When** Ctrl/Cmd+S is pressed; then a rebuild of 400 ms ends while the workspace's message is "2 things free: height, position".
**Then** a "Save as…" dialog opens; the message area shows "Rebuilt in 0.4 s" for 5 s and then the workspace's message again.
