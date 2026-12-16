---
id: TC-6
title: A name needs Enter
verifies: [C10]
---

Framework: Qt Test.

**Given** a field with the value 10.

**When** wal * 2 is typed, with no parameter wal, and the field is left without Enter.

**Then** nothing was asked, no parameter was made, the field still reads wal * 2 with "wal is not a parameter yet. Press Enter to make it, or pick another name" under it, and 10 stays in use.
