---
id: TC-1
title: Finish the Genmitsu
verifies: [C1, C2, C3, C4, C7, C8]
---

**Runner.** Qt Test (shell)

**Given** the shipped Genmitsu profile.

**When** Finish setup is clicked, travel X is typed, and the wizard is closed and opened again.

**Then** it opens at travel X with an empty field, and later at travel Y with X kept.
