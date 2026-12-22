---
id: R-FEAT-034.CR-1
target: R-FEAT-034
kind: revision
version: pending
date: 2026-12-22
issue: "#137"
summary: "as built (#137): the diffuser is built (E4 with the edge named by the click and Translucent white, S4 red ghost, I1 four kinds); the Lip tool offers Two bodies you click; the groove of a lip between two bodies has the gap on both sides (C5)"
from: d4d8349e742f
to: 43598f68f552
---

## Clauses

@ C5 insert after C4
+ A-EVAL-1 MUST give the groove the clearance on both sides of the lip, as the walls of two bodies need not line up.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: Uneven wall and port
-verifies: [C2, C3]
+verifies: [C2, C3, C5]
 ---
@@ -12,2 +12,2 @@
 
-**Then** the lip is 0.9 mm thick everywhere and is interrupted over the port.
+**Then** the lip is 0.9 mm thick everywhere and is interrupted over the port; the groove leaves 0.2 mm (± 0.001) beside it on both sides.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Two bodies that meet on a plane get a lip and a matching groove afterwards. The shape follows the same rules as in the two-part enclosure: the lip is on the inner side of the wall, with the printer's gap. If the wall is uneven, the thinnest place decides. Where an opening such as a USB port crosses the seam, the lip stops on both sides of it. Bodies that do not meet on one plane are refused.
+**Requirement.** Two bodies that meet on a plane get a lip and a matching groove afterwards. The shape follows the same rules as in the two-part enclosure: the lip is on the inner side of the wall, with the printer's gap. If the wall is uneven, the thinnest place decides. Where an opening such as a USB port crosses the seam, the lip stops on both sides of it. Bodies that do not meet on one plane are refused. The groove has the gap on both sides of the lip, since the walls of two separate bodies need not line up.
 
```
