---
id: SCR-ELEC-01.CR-9
target: SCR-ELEC-01
kind: correction
version: pending
date: 2027-01-01
issue: "#129"
summary: "As built (#129): Promote and the jumper button sit in the strip of the view; the Promote dialog as it opens, with its refusals; the jumper panel, Make jumper beside a route that fails, a jumper placed by hand; two fields of the machine for jumper holes and pads"
pins: [definition@0.12.4]
from: 2c87ea6bb530
to: f2610d0a0622
---

## Clauses

@ E10 replace
- Promote | "Milled board", "Perfboard" | opens DLG-ELEC-02. Not built yet (#129)
+ Promote | "Milled board", "Perfboard" | a menu in the strip of the view, for boards with holes that are drawn here; opens DLG-ELEC-02

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -11,3 +11,2 @@
   ToolButton("Route")
-  ToolButton("Promote ▾").id("E10"); Callout(10)
   ToolButton("Design check"); ToolButton("Build sheet")
@@ -36,2 +35,3 @@
       ToolButton("Wire", checked: true).border(.separator).id("E12"); Callout(12)
+      ToolButton("Promote ▾").border(.separator).id("E10"); Callout(10)
       Spacer()
```
