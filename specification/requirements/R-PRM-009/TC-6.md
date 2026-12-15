---
id: TC-6
title: Circles
verifies: [C11]
---

Framework: GoogleTest.

**Given** a = 1 in the project, the setting length = a * 2 of the part Back, and b = Back.length + 1 mm in the project.

**When** a is set to b; a parameter a = b + 1 mm is added in Back.

**Then** the first is refused with the circle and changes nothing; the second is 4 mm, because the two called a are different parameters.
