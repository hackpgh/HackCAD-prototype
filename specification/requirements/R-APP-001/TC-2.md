---
id: TC-2
title: Faulty commands change nothing
verifies: [C3]
---

GoogleTest, core.

**Given** the document from TC-1 and a copy of its serialised text.
**When** it is sent a command of type `does_not_exist`, then one with `schema` 999, then an extrude with the distance `"abc"`.
**Then** each returns an error, naming `type`, `schema` and `distance` in turn, and the text and the log length are unchanged after each.
