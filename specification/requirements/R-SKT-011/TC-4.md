---
id: TC-4
title: A bow tie
verifies: [C5, C6]
---

Framework: Qt Test.

**Given** the Line tool.

**When** a closed outline is drawn through (0,0), (40,30), (40,0), (0,30) and back.

**Then** no region is shaded, the reported crossing is (20,15), and the hint bar reads "This outline crosses itself here".
