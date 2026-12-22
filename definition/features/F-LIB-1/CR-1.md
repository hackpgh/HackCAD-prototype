---
id: F-LIB-1.CR-1
target: F-LIB-1
kind: clarification
version: 0.11.2
date: 2026-12-22
issue: "#320"
summary: "definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320)"
from: 63a2e6a529c6
to: 120c1f03f229
---

## Clauses

@ meta.requires
- [F-TYPE-2, F-PRM-2]
+ [F-TYPE-2, F-TYPE-3, F-PRM-2]
@ AC8 insert after AC7
+ A library file that is too large, faulty, or holds a script or a link is refused and named, and the other parts still load (UC-1).

## Files

(none)
