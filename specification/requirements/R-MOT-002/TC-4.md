---
id: TC-4
title: A run
verifies: [C7, C8, C9]
---

**Runner.** GoogleTest (core); Qt Test (offscreen)

**Given** the 6, 30, 18, 28 mm linkage with a driven crank, and a motor in the window with a clock that the test steps.

**When** the crank is run twice through the same 50 steps, and the run in the window is stopped after some steps.

**Then** both runs give the same positions, the document changes only when the run stops, and one Undo takes the parts back to where it began.
