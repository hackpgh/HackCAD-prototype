---
id: TC-4
title: Assist on screen (S6 step 7)
verifies: [C8]
---

Qt Test.
Given the game controller board without its traces (31 airwires), when each net is selected and Assist is clicked, then the result line ends at "0 errors · 0 unrouted", and one undo brings back the airwires of the last net only.
Given a net without a path, then the hint bar names the nets in the way and unlocking them or a second copper layer is offered; each of the two leads to a routed net with 0 errors.
