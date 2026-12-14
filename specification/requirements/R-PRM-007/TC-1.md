---
id: TC-1
title: From a label
verifies: [C1, C2, C3]
---

Framework: Qt Test.

**Given** a group of corners labelled "Corner radius" at 12.

**When** Make parameter is chosen and accepted; the same is done on a second shape; then undo is pressed once.

**Then** corner_radius = 12 drives the first, and corner_radius_2 is suggested for the second; after the undo only the first exists; the volume never changed.
