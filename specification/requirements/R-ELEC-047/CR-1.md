---
id: R-ELEC-047.CR-1
target: R-ELEC-047
kind: correction
version: pending
date: 2027-01-01
issue: "#129"
summary: "As built (#129): the jumper of the night light is 0.2 in long, the shortest with room for its pads, and its board has 10 holes of 0.9 mm"
from: 9af890d7fdbd
to: 069cdd572c9a
---

## Clauses

(none)

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -7,3 +7,3 @@
 GoogleTest.
-Given the finished night light with J1, then the order is J1, U1, R1, R2, D1, S1, LDR1, the jumper list has J1 with 0.3 in and 7.62 mm, the drill list has 12 × 0.9 mm and 30 × 1.0 mm, the parts list has 220 Ω and 10 kΩ once each, and there is no strip-cut list and no note on open connections.
+Given the finished night light with J1, then the order is J1, U1, R1, R2, D1, S1, LDR1, the jumper list has J1 with 0.2 in and 5.08 mm, the drill list has 10 × 0.9 mm and 30 × 1.0 mm, the parts list has 220 Ω and 10 kΩ once each, and there is no strip-cut list and no note on open connections.
 Given a stripboard with cuts at strip 3 hole 10 and strip 5 hole 12, then both are listed; with 2 unmade connections the sheet says 2.
```
