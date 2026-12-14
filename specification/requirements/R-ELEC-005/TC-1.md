---
id: TC-1
title: Groups for each kind of board
verifies: [C1, C2]
---

GoogleTest.
Given the night-light parts with LDR1 from h19 to h21 and R2 from i19 to the top − rail, when g19 is asked for, then the holes are f19 to j19, the pins are LDR1 and R2, and the net is A0.
Given a 24 × 18 stripboard with a cut at column 10 of strip 3, when hole 12 of strip 3 is asked for, then the holes are columns 11 to 24 of that strip.
Given a perfboard with a bridge between two adjacent pads, then each returns both pads; given a wire between two other pads, then each returns only itself.
