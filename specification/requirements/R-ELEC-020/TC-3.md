---
id: TC-3
title: Stored link, and damage
verifies: [C6, C7, C8]
---

GoogleTest.
Given a project with a linked board, when it is saved, the KiCad file deleted and the project opened, then the board is there with the same parts.
When a move of a part of the linked board is sent, then the result is `linked_read_only`.
Given a file cut off in the middle, then linking is refused with a line number and the project has no new item.
