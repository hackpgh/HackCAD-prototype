---
id: TC-3
title: One click (S9 step 12, S6 step 22)
verifies: [C4, C5, C6, C9]
---

Qt Test.
Given the clean night light and a Ready test profile with mid-job tool changes, when Mill this board is clicked, then the CAM tab shows one setup with five operations (isolation, 0.9 mm drills, 1.0 mm drills, 1.2 mm drills, outline), and posting writes exactly 1 file.
Given the double-sided handheld board, then there are two setups and posting writes 2 files.
Given a board with 1 clearance error, then no job is created and the error is listed; given 1 open connection, then a confirmation is asked.
When a part is moved and Update job is clicked, then the job is current again and a changed feed rate in it is kept.
