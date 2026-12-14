---
id: TC-3
title: A newer file asks first and keeps its version
verifies: [C4, C5]
---

GoogleTest, core.

**Given** a file with the format version current + 1, app version "9.9" and an unknown field.
**When** it is opened without confirmation, then with it, and saved.
**Then** the first call returns "newer format" with "9.9" and no document; the second opens it; the saved file still has the version current + 1 and the unknown field.
