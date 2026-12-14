---
id: TC-4
title: Damaged files
verifies: [C10]
---

**Runner.** GoogleTest (core)

**Given** a text file renamed to .png, a picture cut off half way, and one of 20000 x 20000 pixels.

**When** each is imported.

**Then** each is refused with its own reason, and the project is unchanged.
