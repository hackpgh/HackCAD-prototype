---
id: TC-2
title: Cards and information
verifies: [C3, C4]
---

Qt Test, shell.

**Given** a tool with six steps and one with three, each used six times, and guided mode on.
**When** each is started, and then given a value that fails.
**Then** the first shows "Step 1 of 6 · …"; the second shows no card; and both show the error coach and their Why lines in full.
