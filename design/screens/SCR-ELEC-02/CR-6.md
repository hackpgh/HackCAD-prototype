---
id: SCR-ELEC-02.CR-6
target: SCR-ELEC-02
kind: correction
version: pending
date: 2026-12-31
issue: "#118"
summary: "as built (#118): Assist, Tidy routing and the KiCad suggestion are built, and Add board has a game controller that is ready made"
pins: [definition@0.12.4]
from: 3a7feeda5cef
to: 5740a82083af
---

## Clauses

@ E7 edit
~ Route panel | the selected trace, via or keep-out area,{+ the net that is lit,+} or the traces that are drawn next | its net, Assist, Width, Layer on a two-layer board, Lock, Delete, and Via while [-drawing.-]{+drawing; for a net that is only lit its name and Assist; while a way is looked for,+} Assist [-is-]{+reads+} [-not built yet (#118)-]{+Stop+}
@ E8 edit
~ Design check result | the last{+ check, with Tidy routing beside Design+} check | "0 errors · 0 unrouted", or a list; clicking a row zooms to the place and offers what repairs it; a line below says that emergency stops, batteries, cables and modules are checked with the board closed
@ E20 edit
~ KiCad suggestion | boards over 50 connections | "This board has 64 connections. KiCad is a better tool for it." with Link a KiCad file and Not [-now.-]{+now, in the panel;+} Not{+ now is kept with the board. Link a KiCad file is disabled, as linking is not+} built yet (#117)
@ S4 edit
~ state assist failed: no path for the net → nothing changes, and the hint bar names the nets in the way: "No room for SDA. 5V and GND are in the way." with {+Unlock them and try again where the traces in the way are locked, and Use 2 layers on a board with one copper layer. +}Make [-jumper.-]{+jumper+} [-Not-]{+is not+} built yet [-(#118)-]{+(#129)+}
@ I5 replace
- Assist routes the selected net; clicking a bend afterwards lets the member move it. Not built yet (#118)
+ Assist routes the selected net; clicking a bend afterwards lets the member move it. It goes round locked traces, and a trace drawn by hand is locked; unlocked traces of other nets make room. A search that lasts longer says so and can be ended with Stop or Esc; a part that is not on the board yet is named, and its connection stays open
@ I6 edit
~ drag a trace segment or a bend to move it, a double-click adds a bend; right-click a net ▸ Delete and re-route, Lock, Add a via here or Delete; Tidy routing re-routes every trace that is not [-locked.-]{+locked,+} [-Tidy-]{+where+} [-routing-]{+that+} [-is-]{+makes+} [-not-]{+them+} [-built yet (#118)-]{+shorter+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -107,3 +107,3 @@
     HBoxLayout(spacing: 4) { HBoxLayout(spacing: 4) { Label("Connections made:"); Label("63 / 64") }.id("E19"); Callout(19) }
-    HBoxLayout { PushButton("Design check"); Callout(8) }
+    HBoxLayout { PushButton("Design check"); PushButton("Tidy routing"); Callout(8) }
     VBoxLayout(spacing: 4) {
--- a/prose.md
+++ b/prose.md
@@ -6,4 +6,4 @@
 
-In the running app a part that is dragged keeps its traces where they are; stretching them is the next step (S5).
+In the running app a part that is dragged keeps its traces where they are; stretching them is the next step (S5). Until then, Delete and re-route for the net, or Delete and then Assist, draws them to the new place.
 
-The picture also shows what later issues add: the switcher, Assist, jumpers, overlaps, gaps, the case and KiCad.
+The picture also shows what later issues add: jumpers, overlaps, gaps, the case and KiCad.
```
