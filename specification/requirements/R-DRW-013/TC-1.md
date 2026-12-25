---
id: TC-1
title: Write, change, move
verifies: [C1, C3, C4, C6]
---

Framework: Qt Test.

**Given** a sheet at 1:4 with a front view.

**When** a note of two lines is written on the paper and one with an arrow to an edge; the first is changed and dragged; an empty one is left; all is undone step by step.

**Then** both have the text size of the dimensions; the empty one is not on the sheet; each undo takes back one step; after saving and opening the notes are the same.
