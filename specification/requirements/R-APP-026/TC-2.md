---
id: TC-2
title: Themes and contrast
verifies: [C3, C4]
---

Qt Test, shell.

**Given** the three themes.
**When** each is chosen, the text and background colours of every control are read, and the viewport's outline and background colours are read; then "System" is chosen and the system theme is changed.
**Then** every text pair is at least 4.5:1 and every outline pair at least 3:1; the viewport's background differs per theme; and the app follows the system's change.
