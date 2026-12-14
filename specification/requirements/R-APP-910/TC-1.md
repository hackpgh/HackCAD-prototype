---
id: TC-1
title: A tag makes a pre-release
verifies: [C1, C2, C7, C9]
---

**Given** a fork with a green main branch.
**When** the tag `v0.0.1` is pushed, then `v0.0.2` on a commit with a failing test, then `v0.0.3-rc`.
**Then** the first gives a pre-release with three archives and `SHA256SUMS`, whose hashes match; the second gives no release; the third starts no release run.
