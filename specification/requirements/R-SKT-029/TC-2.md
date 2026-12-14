---
id: TC-2
title: The choice is kept
verifies: [C3, C4, C7]
---

Framework: Qt Test.

**Given** the same lines with the first one locked.

**When** the mouse is put inside the corner and clicked, =bend_angle is typed with 105, and bend_angle then becomes 120.

**Then** the second line points to 105° and then to 120°.
