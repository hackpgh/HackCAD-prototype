---
id: TC-4
title: Keys
verifies: [C5, C7]
---

Framework: Qt Test.

**Given** two circles of radius 8 and 11, both selected.

**When** Shift+E is pressed; then one line and one circle are selected and Shift+O is pressed.

**Then** the radii are equal; then nothing changes, and the hint bar reads "Concentric needs 2 arcs or circles".
