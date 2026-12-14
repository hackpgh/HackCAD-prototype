---
id: TC-1
title: Keep new
verifies: [C1, C2, C3]
---

Framework: GoogleTest.

**Given** the two halves of 30, the right one added last, and a pending width of 50.

**When** Keep new is chosen; then, from the start, Keep new with the left half picked.

**Then** the first time the right half's dimension is gone and the width is 50 with a left half of 30; the second time the left half's dimension is gone and the right half is 30. The first button read "Keep 50 · removes: right half is 30".
