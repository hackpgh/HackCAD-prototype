---
id: TC-3
title: While typing
verifies: [C6, C7, C8]
---

**Runner.** Qt Test (shell)

**Given** the panel with 18 for the rocker.

**When** it is cleared, 1 and then 5 are typed, and the crank's handle is turned.

**Then** the sketch stays while the field is empty, the line changes within 100 ms, and the sketch moves.
