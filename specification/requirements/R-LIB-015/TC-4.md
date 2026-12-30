---
id: TC-4
title: Two lengths of one part
verifies: [C3, C6, C7]
---

Framework: GoogleTest.

**Given** V-slot rails 2040 of one size, inserted with the lengths 300 mm, 500 mm, 30 cm, a parameter worth 300 mm, and as the size has it (500 mm); and a T-track and a washer that are bought.

**When** the parts list and the cut list are read; a rail gets another depth of its screw holes; the parameter is set to 400 mm; one length is patterned three times and the other mirrored, and Keep linked is then switched off; one track gets another length than its size, and one washer another depth.

**Then** the parts list has one line for each length, with 300 mm three times and 500 mm twice, and the cut list says the same; the other depth adds to the line of its length; the rail with the parameter moves to a line of 400 mm; the copies of the pattern, the mirror and the unlinked mirror count on the line of their own length; the line of the changed track gives its length, that of the unchanged one nothing, and the two washers are one line.
