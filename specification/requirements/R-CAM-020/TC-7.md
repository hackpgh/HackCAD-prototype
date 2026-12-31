---
id: TC-7
title: Same answer without a GPU
verifies: [C9, C10]
---

**Runner.** GoogleTest (core)

**Given** the jobs of TC-1 to TC-6.

**When** they are simulated without a picture, and with one that is played at 1x and at 50x. (No part of the check uses the GPU.)

**Then** the lists of findings are equal.
