---
id: TC-2
title: No edits on derived bodies
verifies: [C5, C8]
---

GoogleTest.

**Given** that pattern,
**when** push-pull, fillet, hole and move-face commands are sent to the pattern and to the as-cast body, and a pattern is asked for with a cylinder as parting face,
**then** every command is refused with the message and nothing changes, and the last is refused with "Pick a flat face".
