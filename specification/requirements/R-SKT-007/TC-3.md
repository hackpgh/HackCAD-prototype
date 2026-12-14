---
id: TC-3
title: Turned away
verifies: [C2]
---

Framework: Qt Test.

**Given** a box, and a camera direction that sees its side face at 85° from straight on.

**When** the side face is clicked and S is pressed; then the camera turns until the face is at 60°, and it is repeated.

**Then** the pop-over reads "This face points away from you" the first time; the second time sketch mode opens directly.
