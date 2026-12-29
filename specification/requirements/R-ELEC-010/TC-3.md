---
id: TC-3
title: Check and edit on screen
verifies: [C7, C8, C10]
---

Qt Test.
Given a board with one clearance error and two airwires, when Design check is clicked, then the line reads "1 error · 2 unrouted" and clicking the row centres the view on the error.
When the trace segment is dragged 1 mm away and the check is run again, then it reads "0 errors · 2 unrouted"; one undo brings the error back.
Given a pin on no net, when a trace of net SIG is ended on it, then the window says so and offers "Connect and finish"; nothing is drawn or joined until that is clicked.
