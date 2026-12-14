---
id: TC-5
title: No hidden offsets
verifies: [C14]
---

**Runner.** GoogleTest (core)

**Given** the files of every fixture job, with a template that holds none of the listed commands.

**When** they are searched.

**Then** none holds G28, G30, G53, G92, G10, G43, G43.1 or G49.
