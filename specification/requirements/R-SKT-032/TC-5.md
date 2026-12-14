---
id: TC-5
title: Quiet lines, and a moved label
verifies: [C9, C10]
---

Framework: Qt Test.

**Given** one width dimension.

**When** its label is dragged 20 px outwards, and the project is saved and reopened.

**Then** the line is 1 px wide in the slate colour and the text 12 px with a halo; the label is still 20 px further out after reopening.
