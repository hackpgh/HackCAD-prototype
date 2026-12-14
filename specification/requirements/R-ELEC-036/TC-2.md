---
id: TC-2
title: The checklist (S6 step 18)
verifies: [C4, C5]
---

Qt Test.
Given the handheld with a LiPo 4000 mAh pocket, when Design check is clicked, then a warning reads "Battery: 0 of 3 points confirmed".
When all three are ticked and it is run again, then the row is OK, also after reopening the project; when the battery is exchanged for another, then it reads 0 of 3 again.
