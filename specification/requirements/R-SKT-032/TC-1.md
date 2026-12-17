---
id: TC-1
title: Tiers and extension lines
verifies: [C1, C2, C3]
---

Framework: Qt Test.

**Given** two 60 mm lines end to end and a width of 120 mm over both, below them, and one line of 8 mm (32 px) elsewhere.

**When** the layout is computed.

**Then** the two 60 mm dimension lines are 28 px from the outline and the 120 mm one 50 px, each extension line starts 3 px from its point and ends 6 px past its line, and the 8 mm line has its arrows outside, pointing in.
