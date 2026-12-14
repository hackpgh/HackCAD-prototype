---
id: TC-4
title: Without a native window
verifies: [C8]
---

Qt Test, shell.

**Given** the box in a window of Qt's `offscreen` platform, which has no native windows.
**When** the window is painted.
**Then** left of the view controls, the viewport shows exactly the off-screen image of the scene.
