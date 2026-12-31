---
id: R-WOOD-016.CR-3
target: R-WOOD-016
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
from: f9cf878b9e23
to: e82b552f8a78
---

## Clauses

@ C10 edit
~ A-UI-1 MUST name below the list the parts from a stock that are made another way, [-and -]those that cannot be [-computed.-]{+computed, and the drawn parts that are not placed in Assembly while others are.+}
@ C11 insert after C10
+ A-WOOD-1 MUST count each part as often as it is placed, by the count of R-ASM-010, and once while nothing is placed.

## Files

```diff
--- /dev/null
+++ b/TC-8.md
@@ -0,0 +1,13 @@
+---
+id: TC-8
+title: Quantities follow the assembly
+verifies: [C10, C11]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a leg placed four times, a mirrored copy among them, and a drawn part that is not placed.
+
+**When** the cut list is read, before and after the placing.
+
+**Then** the leg has the quantity 1 before and 4 after, and the part that is not placed is named and has no row.
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** The cut list is worked out from the parts each time, so it is never out of date. Parts are grouped by stock; equal ones share a row with a quantity, such as "Leg × 4". Each row has the part, quantity, thickness, width, length (along the grain), grain and notes, with the largest parts first. "Rough sizes" adds 1/4 in of thickness and 1 in of length for milling, for rough boards only. A part that has no stock yet is listed apart with "Pick a stock". Clicking a row selects its parts in the model, and the reverse. The list can be saved as CSV, with sizes as fractions and as decimals, or only as decimals in a project in millimetres. A panel glued up from boards is listed as its boards, and a turned part as the blank it is turned from. Parts that are printed, routed on a CNC machine or made in another way are not in the list; a line below names those that have a stock, so that nobody misses one.
+**Requirement.** The cut list is worked out from the parts each time, so it is never out of date. Parts are grouped by stock; equal ones share a row with a quantity, such as "Leg × 4". Each row has the part, quantity, thickness, width, length (along the grain), grain and notes, with the largest parts first. "Rough sizes" adds 1/4 in of thickness and 1 in of length for milling, for rough boards only. A part that has no stock yet is listed apart with "Pick a stock". Clicking a row selects its parts in the model, and the reverse. The list can be saved as CSV, with sizes as fractions and as decimals, or only as decimals in a project in millimetres. A panel glued up from boards is listed as its boards, and a turned part as the blank it is turned from. Parts that are printed, routed on a CNC machine or made in another way are not in the list; a line below names those that have a stock, so that nobody misses one. Once parts are placed in Assembly, each counts as often as it is placed, by the same count as the parts list (R-ASM-010): a leg placed four times is four legs. A drawn part that is not placed while others are is not listed, and the line below names it. While nothing is placed, each part counts once.
 
```
