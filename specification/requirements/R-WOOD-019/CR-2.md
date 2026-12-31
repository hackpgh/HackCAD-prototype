---
id: R-WOOD-019.CR-2
target: R-WOOD-019
kind: revision
version: pending
date: 2026-12-30
issue: "#418"
summary: "as built (#418): one count for every list: the cut list, lumber order, sheet layout, plan set, print quantities and export by process count each part as often as it is placed in Assembly, and name the drawn parts that are not placed"
from: 56f70957bdfa
to: 01c96cb89a3e
---

## Clauses

@ C1 edit
~ A-DRW-1 MUST make these sheets in this order: Overall with front, side and top views and the outer sizes; Exploded with numbered parts in build order; one per distinct cut part with its dimensions and [-quantity;-]{+its quantity in the cut list;+} Joinery details with one enlarged view per kind of joint, when there are joints; Cut list; and Sheet layout when there are sheet parts.
@ C8 edit
~ A-DRW-1 MUST make no page of its own for a part that cannot be computed, {+or that is not placed in Assembly while others are, +}and A-UI-1 names every such part in the window.

## Files

```diff
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,13 @@
+---
+id: TC-5
+title: Pages for what is placed
+verifies: [C1, C8]
+---
+
+**Runner.** GoogleTest (core)
+
+**Given** a part placed several times and a drawn part that is not placed.
+
+**When** the plan set is made.
+
+**Then** the page of the first says how many to make, the same number as in the cut list; the second has no page, and the printed cut list names it.
--- a/prose.md
+++ b/prose.md
@@ -4,3 +4,3 @@
 2. **Exploded:** parts numbered in build order.
-3. **One sheet per part** that is cut, with its dimensions and how many to make. Equal parts share a sheet.
+3. **One sheet per part** that is cut, with its dimensions and how many to make, as in the cut list. Equal parts share a sheet.
 4. **Joinery details:** each kind of joint, enlarged.
@@ -9,3 +9,3 @@
 
-Dimensions are fractions to 1/32 in. Parts with curves can have a full-size template, spread over pages; it is ticked at first. The member can leave sheets out or change their order, and the choice is remembered. The sheets are drawn from the model each time. If Test fit still has open reports, the window says so, but the plans can be exported. A part with a failed step has no page and is not in the cut list; the window and the printed cut list name it.
+Dimensions are fractions to 1/32 in. Parts with curves can have a full-size template, spread over pages; it is ticked at first. The member can leave sheets out or change their order, and the choice is remembered. The sheets are drawn from the model each time. If Test fit still has open reports, the window says so, but the plans can be exported. A part with a failed step has no page and is not in the cut list; the window and the printed cut list name it. The same goes for a drawn part that is not placed in Assembly while others are.
 
```
