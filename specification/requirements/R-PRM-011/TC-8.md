---
id: TC-8
title: One name, two parameters
verifies: [C13]
---

Framework: GoogleTest.

**Given** wall in the project and another wall in the part Back, and rib = wall * 2 in Back.

**When** both walls are copied; the project's wall and rib are copied; the wall of Back and rib are copied.

**Then** the first two are refused and say to copy one after the other; the third arrives in the project of another file, with rib twice its wall.
