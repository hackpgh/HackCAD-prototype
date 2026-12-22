---
id: F-ELEC-3.CR-1
target: F-ELEC-3
kind: clarification
version: 0.11.2
date: 2026-12-22
issue: "#320"
summary: "definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320)"
from: 20b0cf06a610
to: 6142b8aca40b
---

## Clauses

@ AC14 insert after AC13
+ A project file without a netlist opens and saves unchanged, fields from a newer version are kept, and a broken or oversized netlist is refused (UC-4).
@ AC15 insert after AC14
+ Each change to parts, nets or layouts is one Undo, and the circuit export is grey with a reason until the circuit has a part (UC-4).

## Files

(none)
