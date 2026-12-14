---
id: TC-4
title: Two new names, and Esc
verifies: [C6, C7, C9]
---

Framework: Qt Test.

**Given** an extrude distance of 10.

**When** =base_h + lip_h and Enter are typed, and 8 is given; the second question is left with Esc.

**Then** two questions were asked, no parameter exists, and the field still reads =base_h + lip_h.
