---
id: TC-2
title: Filters combine
verifies: [C3, C4]
---

Framework: Qt Test.

**Given** the same project with the tag "openings" on one case sketch and one board sketch.

**When** the part Case is chosen, then the tag "openings" as well, then Not used as well.

**Then** three cards remain, then one, then none, with "No sketch matches" and Clear filters.
