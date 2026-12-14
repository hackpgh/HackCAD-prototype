---
id: TC-2
title: The three filters
verifies: [C4, C7]
---

Framework: Qt Test.

**Given** a rectangle with four rules and two dimensions, plus an unresolved clash on its width.

**When** Show all, Show dimensions and Show none are chosen in turn.

**Then** the visible marks and dimensions are all; then the dimensions and the clashing items; then only the clashing items.
