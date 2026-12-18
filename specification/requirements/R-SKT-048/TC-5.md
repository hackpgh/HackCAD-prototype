---
id: TC-5
title: The choice is the member's
verifies: [C7]
---

Framework: Qt Test.

**Given** member Ana who hid the bodies, and member Ben with a new profile, and a project with two sketches.

**When** Ben opens the second sketch; Ana opens it, finishes it and opens it again, and opens a sketch of another project; the project file is compared with the one before.

**Then** Ana's sketches open with the bodies hidden, in both projects; Ben's opens with the bodies shown; the bodies show between Ana's sketches; the choice changes nothing in the project, and the project file holds nothing of it.
