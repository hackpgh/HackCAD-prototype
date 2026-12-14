---
id: TC-2
title: An unrecorded library is named
verifies: [C3]
---

**Given** a fixture manifest that adds `fmt`, with no entry for it, and a second fixture whose `eigen3` entry has no licence.
**When** the check runs on each.
**Then** the first fails with a line containing `fmt` and `no entry`; the second fails with `eigen3` and `licence`.
