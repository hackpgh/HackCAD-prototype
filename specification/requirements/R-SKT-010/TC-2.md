---
id: TC-2
title: Alt draws as is
verifies: [C6]
---

Framework: Qt Test.

**Given** the Line tool with Alt held.

**When** a line at 1° is drawn, ending 4 pixels from an existing point; then a rectangle is drawn with Alt held.

**Then** the line has no constraints and is at 1°; the rectangle's corners are joined, and it has no rule that ties it to other geometry.
