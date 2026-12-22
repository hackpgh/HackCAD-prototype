---
id: F-FEAT-12.CR-1
target: F-FEAT-12
kind: clarification
version: 0.11.2
date: 2026-12-22
issue: "#320"
summary: "definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320)"
from: f4f0f6b9c0b0
to: fe874b3407d3
---

## Clauses

@ meta.requires
- [F-FEAT-7, F-FEAT-8]
+ [F-FEAT-7, F-FEAT-8, F-PRT-1]
@ AC4 edit
~ A hinge{+ strip+} thinner than the [-printer-]{+printer's+} [-can-]{+nozzle+} [-make-]{+width+} is refused, and [-the-]{+that+} [-smallest thickness-]{+width+} is [-named-]{+named, for example 0.4 mm+} (UC-1).
@ AC6 insert after AC5
+ A zigzag spring without room for its turns and travel is shown red with the reason and is not added (UC-1).
@ AC7 insert after AC6
+ Each snap fit, hinge or spring added is one Undo, and its clearance and where it came from are those of the printer profile (UC-1).

## Files

(none)
