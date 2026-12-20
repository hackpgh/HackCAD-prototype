---
id: R-FEAT-014.CR-1
target: R-FEAT-014
kind: correction
version: 0.19.11
date: 2026-12-20
issue: "#41"
summary: "as built (#41): the shell's section is drawn in the panel and the 3D view is left as it was (SCR-MODEL-07 E5, I2, R-FEAT-013 C4, TC-4); a closed hollow ghost needs a selected body (S1); the thinnest place and a face that cannot lean are outlined in red with the core's reason (S2, S3); ribs lie along the longest side (R-FEAT-014 C2)"
from: b0fec1a55a84
to: 8c9f9c77b50a
---

## Clauses

@ C2 edit
~ A-EVAL-1 MUST join the layers by the given number of ribs (0 to 12), evenly spaced [-round-]{+along the longest side of+} the body{+ in the gap+} under the face opposite the [-opening,-]{+opening (the top of a closed body),+} with a rib thickness equal to the liner.

## Files

(none)
