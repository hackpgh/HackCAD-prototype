---
id: TC-5
title: Nothing drawn, nothing kept
verifies: [C1, C7]
---

Framework: Qt Test.

**Given** a project with one box.

**When** S is pressed with nothing selected; then the top face is clicked and Finish sketch is clicked straight away.

**Then** the hint bar first reads "Click a flat face or a plane to sketch on"; afterwards the history holds the box only.
