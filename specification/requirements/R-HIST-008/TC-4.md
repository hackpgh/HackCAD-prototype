---
id: TC-4
title: A double-click leaves the bar
verifies: [C9, C6]
---

Framework: Qt Test, `timeline_test`.

**Given** a part of three steps with the bar at the end, then with the bar between two steps.

**When** a step before the bar is double-clicked, and then one behind it.

**Then** the first opens and the bar is where it was; the second opens with the bar at that step; a single click still rolls back.
