---
id: TC-1
title: A memory error fails the sanitizer job
verifies: [C1]
---

**Given** a trial branch with a GoogleTest case that reads element 4 of a 4-element heap array, and another that overflows a signed integer.
**When** CI runs.
**Then** the sanitizer job fails with `heap-buffer-overflow` for the first and `signed integer overflow` for the second.
