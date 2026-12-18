---
id: TC-3
title: A narrow window keeps the common tools
verifies: [C4]
---

Framework: Qt Test.

**Given** a new Woodworking project with nothing selected, tool pictures shown.

**When** the window is narrowed until the toolbar cannot hold every tool, and then further, step by step.

**Then** Exploded view, then Arrange, then Joinery, then Cut from stock move into "More ▾" before any common tool does; only when all four are there does Measure follow, then Combine.
