---
id: TC-2
title: Fusion style on every system
verifies: [C1, C5]
---

**Given** the app started on Windows, macOS and Linux in the light theme (Qt Test).
**When** the style's name is read and the main window is captured.
**Then** the name is `fusion` on all three, also in the dark theme; every pair of text and ground colours in both palettes has a contrast of 4.5:1 or more; letters can be told apart, so a font was found; and the run offers a picture of 1440 × 900 pixels in the download `screens-<preset>`.
