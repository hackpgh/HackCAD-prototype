---
id: TC-2
title: One fault each
verifies: [C4, C5, C6]
---

GoogleTest.
Given rules 0.6 / 0.4 mm, when two parallel 0.6 mm traces of nets A0 and D2 have centres 0.9 mm apart, then there is one clearance error with nets A0 and D2, measured 0.30 and required 0.40.
And each of these gives exactly one error of its kind: a 0.3 mm trace, a 1 mm hole whose edge is 0.8 mm from the outline, two holes 0.4 mm apart, a pad beyond the outline, two overlapping parts on the top, a trace in a keep-out area, a mounting hole through a trace, a surface pad on the top of a board with copper on the bottom only.
And two overlapping parts on opposite sides give none.
And a board without faults but with one airwire reports 0 errors and 1 unrouted.
