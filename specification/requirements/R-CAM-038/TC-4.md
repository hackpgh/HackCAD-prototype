---
id: TC-4
title: The board is deleted
verifies: [C6, C7]
---

**Runner.** Qt Test (shell)

**Given** a job made from a board.

**When** the board is deleted.

**Then** the job stays visible with "Choose another board", and posting is refused.
