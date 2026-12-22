---
id: TC-3
title: Names and announcements
verifies: [C5, C6]
---

Qt Test reading the accessibility tree. The names are checked by `screen_words_test` on every registered screen and state; the units of value fields and the announcements are not checked yet.

**Given** every screen opened once.
**When** the tree is walked; then the arrow keys step to the top face and an extrude of 12 mm is committed.
**Then** no focusable control lacks a name, value fields name their unit, and the announcements are "Top face of Extrude 1" and "Extrude 2 added, 12 mm".
