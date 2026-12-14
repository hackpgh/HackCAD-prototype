---
id: TC-1
title: No type without a sentence
verifies: [C1, C3, C4]
---

**Runner.** GoogleTest (core)

**Given** the list of operation types.

**When** each is looked up in the strings.

**Then** every one has a sentence of at most 90 characters, and a made-up type in the test fails the check.
