---
id: TC-3
title: Banner (S6 step 2b)
verifies: [C1, C8]
---

Qt Test.
Given the project open with a linked board, when the file is overwritten with a version in which 2 parts moved, then within 2 s the banner reads "Controller board reloaded from KiCad: 2 parts moved." and Show changes lists both.
When the file is deleted, then the banner offers Locate file and the board is still shown; picking the file at a new place removes the banner.
