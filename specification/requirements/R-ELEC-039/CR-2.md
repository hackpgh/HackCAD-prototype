---
id: R-ELEC-039.CR-2
target: R-ELEC-039
kind: correction
version: pending
date: 2027-01-01
issue: 124
summary: "As built (#124): JPEG opens where Qt or the operating system can read it; PNG opens everywhere"
from: 1d930bfe91ec
to: 25ad3fdcf2c8
---

## Clauses

@ C1 edit
~ A-UI-1 MUST open [-JPEG and -]PNG photos,{+ JPEG where Qt or the operating system can read it,+} and HEIC where the operating system [-can read it,-]{+can,+} turned upright by their own orientation mark, and judge a file by its content and not by its name.

## Files

(none)
