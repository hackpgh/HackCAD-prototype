---
id: TC-5
title: What is typed stays
verifies: [C11]
---

Framework: Qt Test.

**Given** wall = 2, with "3 + " typed in the field of its value.

**When** the project changes by a command from elsewhere, the panel is closed and opened again, and 1 and Enter are typed.

**Then** "3 + " was still in the field after each of these, wall stayed 2 until Enter, and then it is 4. A new row with only a name keeps it when the focus goes elsewhere.
