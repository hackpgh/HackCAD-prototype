---
id: TC-4
title: Nothing is changed
verifies: [C8, C10]
---

Qt Test, shell.

**Given** a saved project with a sketch open and a line half drawn.
**When** Measure is started from the toolbar, three sizes are read and Esc is pressed twice.
**Then** the project shows no unsaved change, the history has the same steps, the saved file is byte-identical after saving again, and the line can be finished from its first point.

Test: `viewport_measure_test` `anOpenSketchStaysAsItWas`.
