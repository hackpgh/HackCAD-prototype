---
id: TC-5
title: The app follows the system's theme
verifies: [C1]
---

**Given** the app's palette on a computer with a display (`screens_test followsTheSystem` with `QT_QPA_PLATFORM=cocoa`, `windows` or `xcb`; skipped without a display).
**When** the system's colour scheme changes to the other one.
**Then** the palette changes to that theme, also for menus, and the style is still `fusion`.
