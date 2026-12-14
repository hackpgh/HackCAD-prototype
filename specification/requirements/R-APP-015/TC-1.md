---
id: TC-1
title: The list
verifies: [C1, C3]
---

Qt Test, shell.

**Given** a new member profile, and projects p1 to p11 opened in order, with p5 opened a second time at the end through a different path to the same file.
**When** the start screen is shown.
**Then** it lists 10 projects: p5 first, then p11, p10, p9, p8, p7, p6, p4, p3 and p2; another member's profile on the same computer lists none.
