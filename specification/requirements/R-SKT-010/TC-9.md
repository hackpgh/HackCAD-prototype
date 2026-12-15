---
id: TC-9
title: The reach at 200 %
verifies: [C11]
---

Framework: Qt Test, `viewport_drawing_test`.

**Given** a line from (30, 10), at interface scales of 100 % and 200 %.

**When** another line ends 12 pixels beside that point.

**Then** it is joined to it at 200 %, and not at 100 %, where it ends at the pointer.
