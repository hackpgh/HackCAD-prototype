---
id: TC-1
title: All four play through
verifies: [C1, C2, C3, C4]
---

Qt Test on the three systems, with the network blocked and an empty library folder.

**Given** the four tutorial files.
**When** each is played by carrying out its steps.
**Then** all are complete; each has at most 12 steps; each feature list has at least one sketch and one push-pull, and each run contains a changed value; and the last step leaves a `.3mf` or `.stl`, a PDF plan, an `.stl` and a PDF drawing.
