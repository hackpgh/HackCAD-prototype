---
id: SCR-SHELL-06.CR-8
target: SCR-SHELL-06
kind: clarification
version: 0.8.1
date: 2026-12-15
issue: "#168"
summary: "design audit (#168): as built: floor grid icon in the mockup, AC13 and AC14 satisfied, greyed sketch tools named, empty paste set line"
pins: [definition@0.4.3]
from: 486481a6ad95
to: 3e469dd3b70b
---

## Clauses

@ meta.satisfies
- [F-VIEW-1.AC1, F-VIEW-1.AC2, F-VIEW-1.AC3, F-VIEW-1.AC5, F-VIEW-1.AC6, F-VIEW-1.AC7, F-VIEW-1.AC8, F-VIEW-2.AC2, F-VIEW-6.AC3]
+ [F-VIEW-1.AC1, F-VIEW-1.AC2, F-VIEW-1.AC3, F-VIEW-1.AC5, F-VIEW-1.AC6, F-VIEW-1.AC7, F-VIEW-1.AC8, F-VIEW-1.AC13, F-VIEW-1.AC14, F-VIEW-2.AC2, F-VIEW-6.AC3]
@ E11 edit
~ Icon row: E8, E9, E10 and E2 side by side in one row, pictures without words | - | directly under E1 or E7 and centred on it; each button 24 × 24 px at 100 [-%;-]{+% (larger with the interface scale);+} no frame or background until it is pointed at, focused or on

## Files

```diff
--- /dev/null
+++ b/floor.svg
@@ -0,0 +1,3 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="24" height="24" fill="none" stroke="#4a5058" stroke-width="1.2" stroke-linecap="round">
+<path d="M8 6h8M5.5 11h13M3 17h18M2 22h20"/><path d="M10.5 6L6 22M13.5 6L18 22M12 6v16"/>
+</svg>
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -30,3 +30,3 @@
           HStack(spacing: 8) { Image("SCR-SHELL-06/axes.svg").resizable().frame(width: 84, height: 84).id("E7").ref("F-VIEW-1.AC5"); Callout(7) }
-          HStack(spacing: 2) { ToolButton("◧"); ToolButton("✋"); ToolButton("⟳"); ToolButton("⬚") }
+          HStack(spacing: 2) { ToolButton("◧"); ToolButton("✋"); ToolButton("⟳"); Image("SCR-SHELL-06/floor.svg").resizable().frame(width: 24, height: 24) }
         }
@@ -40,3 +40,3 @@
           HStack(spacing: 8) { Callout(1); Image("SCR-SHELL-06/cube.svg").resizable().frame(width: 78, height: 73).id("E1").ref("F-VIEW-1.AC1") }
-          HStack(spacing: 2) { ToolButton("✛").id("E8").ref("F-VIEW-1.AC8"); ToolButton("✋").id("E9").ref("F-VIEW-1.AC7"); ToolButton("⟳").id("E10"); ToolButton("⬚").id("E2"); ToolButton("◪").id("E3").ref("F-VIEW-2.AC2") }.id("E11")
+          HStack(spacing: 2) { ToolButton("✛").id("E8").ref("F-VIEW-1.AC8"); ToolButton("✋").id("E9").ref("F-VIEW-1.AC7"); ToolButton("⟳").id("E10"); Image("SCR-SHELL-06/floor.svg").resizable().frame(width: 24, height: 24).id("E2"); ToolButton("◪").id("E3").ref("F-VIEW-2.AC2") }.id("E11")
           HStack(spacing: 10) { Callout(8); Callout(9); Callout(10); Callout(2); Callout(3) }
```
