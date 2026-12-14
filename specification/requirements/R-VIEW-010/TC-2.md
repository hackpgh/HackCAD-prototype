---
id: TC-2
title: Starting state per workspace
verifies: [C3]
---

Qt Test, shell.

**Given** the same project just opened.
**When** Model and Print are opened, print colours are chosen in Model, and both are visited again.
**Then** Model starts with materials and Print with print colours; afterwards both show print colours.
