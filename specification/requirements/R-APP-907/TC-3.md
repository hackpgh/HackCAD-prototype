---
id: TC-3
title: A difference leaves evidence
verifies: [C4]
---

**Given** an accepted baseline for `S7.01` on Linux and a build in which one toolbar button has moved 10 pixels.
**When** the step runs in CI.
**Then** it fails, and the run offers `S7.01.new.png`, `S7.01.baseline.png` and `S7.01.diff.png`, with the button's old and new place marked in the last one.
