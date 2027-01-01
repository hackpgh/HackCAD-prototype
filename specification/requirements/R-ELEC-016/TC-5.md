---
id: TC-5
title: A linked board
verifies: [C10]
---
GoogleTest.
Given a board linked from KiCad, when its milling job is asked for, then it is refused and the import of copper layers is named, and no job is made.
Given an ordinary job of its body, then no file is written, with the same reason.
Given the milling job of a drawn board, when the linked board is chosen for it, then that is refused and the job stays as it was.
