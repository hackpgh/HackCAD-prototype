---
id: TC-1
title: The marked language
verifies: [C1, C4]
---

Qt Test, shell.

**Given** a generated catalogue in which every text is wrapped, such as "[!! Save !!]", placed in the translations folder.
**When** the app starts with it and every screen, menu and dialog is opened.
**Then** every visible text is marked, except names the member typed, numbers and units, and file names.
