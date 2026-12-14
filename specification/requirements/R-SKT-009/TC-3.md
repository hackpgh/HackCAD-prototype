---
id: TC-3
title: The toaster window
verifies: [C5]
---

Framework: Qt Test.

**Given** the Ellipse tool.

**When** (0,40) is clicked, the long axis is dragged sideways and typed as 50, and the short axis is typed as 30.

**Then** the ellipse spans x from −25 to 25 and y from 25 to 55, and both axes are driving dimensions.
