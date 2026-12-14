---
id: TC-1
title: 500 mixed changes there and back
verifies: [C1, C2]
---

GoogleTest, core; random seed fixed at 1.

**Given** an empty document, and 500 random commands (create, edit, rename and delete parts and features), recording the serialised text after each.
**When** undo runs 500 times, then redo 500 times.
**Then** the text after each undo and redo equals the recorded text for that position; the 501st undo returns "nothing to undo" and changes nothing.
