---
id: TC-4
title: Values out of range
verifies: [C6]
---

Framework: Qt Test.

**Given** the Polygon tool, and then the Slot tool.

**When** 2 sides are typed; then a slot of length 5 and width 6 is typed.

**Then** the messages are "A polygon needs 3 to 64 sides" and "A slot can't be shorter than it is wide", and the sketch is empty.
