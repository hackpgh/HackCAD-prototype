---
id: TC-2
title: A chain of lines with a tangent arc
verifies: [C1, C2]
---

Framework: Qt Test.

**Given** the Line tool.

**When** (0,0) and (40,0) are clicked, the mouse drags from (40,0) to (50,10), and (50,40) is double-clicked.

**Then** there are two lines and an arc, joined at (40,0) and (50,10), with a tangent rule at (40,0), and the tool is ready to start a new chain.
