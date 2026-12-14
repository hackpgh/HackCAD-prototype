---
id: TC-4
title: Hover, search and nothing to show
verifies: [C4, C6, C7]
---

Framework: Qt Test.

**Given** a part with 12 named features behind another part, and a plain box with none.

**When** the list opens for the first, "slot" is typed and the one result is hovered; then it opens for the second.

**Then** one row remains and its feature is drawn highlighted in front of the hiding part; the second list reads "This part has no named features · Click its edges or faces instead".
