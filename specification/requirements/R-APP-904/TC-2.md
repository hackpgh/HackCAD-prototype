---
id: TC-2
title: One failing system does not stop the rest
verifies: [C2, C4, C6]
---

**Given** a trial branch with a GoogleTest case that fails only when `_WIN32` is defined.
**When** it is pushed.
**Then** the Windows job fails, the macOS and Linux jobs finish green, and the Windows job still offers a JUnit file that names the failed case.
