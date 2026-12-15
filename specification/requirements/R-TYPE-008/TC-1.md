---
id: TC-1
title: Every tool is found
verifies: [C2, C3, C6]
---

Qt Test, shell.

**Given** a project of each type.
**When** the exact name of each registered tool is typed, then "fil"; and a woodworking tool is run in a 3D print project.
**Then** each tool is the first result for its name; "fil" gives Fillet first; results show within 100 ms; and the project's type and tool sets are unchanged.

How the 100 ms is measured (`CommandSearchTest::itIsFast`): the window and the open search are on the screen first, as they are
before a member can type, so their first showing is not charged to a key. Then "e", "fil", "a s" and "qqq" are each set into an
empty field three times, and each time runs from setting the text until the results are laid out and painted. The best of a
text's three times must be under 100 ms, because a busy computer holds up the search as well; every time is written to the log.
The same measurement of a search slowed by 110 ms on purpose must come out at 100 ms or more, so the test does notice a slow search.
