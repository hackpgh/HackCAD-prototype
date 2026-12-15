---
id: TC-5
title: A name keeps its meaning
verifies: [C9, C10]
---

Framework: GoogleTest.

**Given** gap = 1 in the project and 3 in Back, slot = gap * 2 in Back, and lid_t = gap + 1 mm in the project.

**When** slot is moved to the project; lid_t is moved to Back, and then to Front; a parameter of Back is renamed to a name of the project that a formula in Back uses; a parameter wall that Front uses too is moved to Back.

**Then** the first two are refused and say which gap is meant; lid_t in Front is still 2 mm; the new name is refused; the last is refused with the place in Front.
