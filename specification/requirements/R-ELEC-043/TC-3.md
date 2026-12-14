---
id: TC-3
title: Drag on screen
verifies: [C1, C6]
---

Qt Test.
Given the same night light, when S1 is dragged without pausing, then its traces end at its pads in every captured frame and a ghost marks the old place.
When the pointer rests for 100 ms, then routing runs once; after the drop, one undo makes the saved document equal to the one before the drag.
