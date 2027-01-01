---
id: TC-3
title: Ghost and chip (S6 step 4)
verifies: [C1, C2, C4, C7, C8]
---

Qt Test.
Given a 220 × 88 mm board in a project without a case, then the Board view shows a 240 × 108 mm dashed outline labelled REF, and the board's snapshot is the same as without it.
When a display is selected, Place from case and the window are clicked, then its chip reads "Case → Part"; a click on the arrow makes it "Part → Case".
When the window is moved by 5 mm, then the display is 5 mm further on without another click, and one Undo takes both back.
