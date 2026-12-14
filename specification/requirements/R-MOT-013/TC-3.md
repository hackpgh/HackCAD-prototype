---
id: TC-3
title: One shaft, and a loose end
verifies: [C4, C6]
---

**Runner.** GoogleTest (core)

**Given** a motor with one shaft, and a mechanism with a joint to a lever that is not selected.

**When** each is mirrored.

**Then** the first has Shared input off with the reason, and its own drive in step; the second names the joint to the lever.
