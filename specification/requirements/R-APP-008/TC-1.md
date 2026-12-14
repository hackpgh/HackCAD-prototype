---
id: TC-1
title: Kill at a random moment
verifies: [C1, C2]
---

GoogleTest, core; 50 runs with fixed seeds.

**Given** a child process that executes random commands, undos and redos and prints each ID once it is reported as done, with autosave set to 2 s.
**When** the child is killed without warning after 1 to 10 s, all 50 running at the same time, and its document is recovered.
**Then** in every run the recovered document equals a reference built from the printed IDs, or from those plus one more, and 10 undos give the expected earlier states.
