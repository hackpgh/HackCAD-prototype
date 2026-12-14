---
id: TC-1
title: Three parts at once
verifies: [C1, C2, C5]
---

Framework: Qt Test.

**Given** a four-hole pattern at 31 mm in part Plate, linked into the parts Bracket, Cover and Lid, with the holes cut in each.

**When** the instance in Bracket is double-clicked, the spacing becomes 35, and the sketch is finished.

**Then** the source opens with "Changes affect 3 parts"; afterwards the holes are 35 apart in Plate, Bracket, Cover and Lid.
