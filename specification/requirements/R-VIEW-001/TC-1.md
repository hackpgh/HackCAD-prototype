---
id: TC-1
title: A box on three systems
verifies: [C1, C2, C7]
---

Qt Test, shell, in CI on macOS, Windows and Linux (software device where there is no GPU).

**Given** a 40 × 20 × 10 mm box in the isometric view.
**When** the window is captured and the same scene is drawn off-screen at the same size.
**Then** the renderer reports Metal, Direct3D 12 and Vulkan respectively; three faces with three different shades and nine visible edges are found; and the two images differ in at most 0.5 % of the pixels.
