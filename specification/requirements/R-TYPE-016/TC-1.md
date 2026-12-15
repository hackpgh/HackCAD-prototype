---
id: TC-1
title: Sizes in points
verifies: [C1, C2, C3, C5]
---

Qt Test, shell.

**Given** a project with tool sets on and "Show all tools" on, at device pixel ratio 1 and then 2 (QT_SCALE_FACTOR=2 offscreen).
**When** the fonts of every tool button, segment, header and "More ▾" are read; a tool's hover card is shown; then the application font is set to 20 pt.
**Then** each name's point size is at least the application font's and none has a pixel size set, at both ratios; the description is 1.5 pt smaller than the application font and at least 11 pt on macOS or 8 pt elsewhere; and at 20 pt the toolbar is tall enough for every name's font height, with no name cut off.
