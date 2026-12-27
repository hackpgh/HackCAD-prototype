---
id: TC-3
title: A narrow window keeps the common tools
verifies: [C4]
---

Framework: Qt Test.

**Given** a new Woodworking project with nothing selected, tool pictures shown.

**When** the window is narrowed until the toolbar cannot hold every tool, and then further, step by step.

**Then** Parameters, then Text, Test fit, Arrange, Turning profile, Drawers, Cabinet, Joinery, Panel from boards and Cut from stock move into "More ▾" before any common tool does; only when all of them are there does Measure follow, then Combine.
