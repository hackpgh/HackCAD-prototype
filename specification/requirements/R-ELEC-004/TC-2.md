---
id: TC-2
title: Shorted part and lead stretch
verifies: [C2, C4, C5]
---

GoogleTest.
Given R1 in the parts-to-place list with a lead span of 0.2 to 1.2 in, when both leads are in column 18 rows a and e, then the reason is `shorted` with column 18.
When its leads are in a18 and a22, then it is placed, its span is 4 holes, and the list no longer holds R1; one undo puts it back.
When the second lead is asked to go to a31 or to a19, then the request is refused (off the board, and shorter than the shortest span).
