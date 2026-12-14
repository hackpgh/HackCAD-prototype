---
id: TC-3
title: Blue dot and keyboard
verifies: [C7, C8]
---

Qt Test.

**Given** a rectangle with both sizes but no position, extruded.

**When** the bar gets the focus, Right and Space are pressed; then the sketch is locked to the origin.

**Then** sketch and extrude show the dot at first; Space suppresses Extrude 1; after locking both dots are gone.
