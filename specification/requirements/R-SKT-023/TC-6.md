---
id: TC-6
title: The waiting rule is a row of the list
verifies: [C9]
---

Qt Test `ViewportClashTest::theListHasItToo`.

**Given** the two halves in an open sketch, and the list of rules.

**When** 50 is typed for the width, and then Esc is pressed.

**Then** while the card is open the list has one row more, which is marked "not added yet"; after Esc the list is as it was before.
