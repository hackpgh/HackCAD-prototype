---
id: SCR-ELEC-01.CR-5
target: SCR-ELEC-01
kind: correction
version: pending
date: 2026-12-30
issue: "#127"
summary: "As built: the Wires panel, the wire tools in the strip of the view, the next connection, the underside, the status block, extra wires with their reason and the messages under the board are described as the app shows them; the view switcher (#128) and Promote (#129) are still to come (#127)"
pins: [definition@0.12.4]
from: eff111898e53
to: 977b51b949cd
---

## Clauses

@ E8 replace
- Wires panel | the netlist's connections | one row per connection still to make, ticked when made; the next one is marked; heading "Wires × 2 · 7 to go". Not built yet (#127)
+ Wires panel | the netlist's connections | heading "Wires × 2 · 7 to go"; one row per connection, such as "D2: U1 to S1": ✓ in front of one that is made, ▸ and bold for the next one, ○ for the others; a click on one still to make makes it the next; under the list "Remove connection" for the picked row; a wire selected on the board is named with its length above "Delete the wire"
@ E9 edit
~ Wire style | "Flat jumper" or "Flexible" | applies to the next wire; flat wires lie [-straight-]{+straight,+} and [-show-]{+a+} [-their-]{+selected one shows its+} length in [-inches.-]{+inches;+} [-Not-]{+flexible+} [-built-]{+wires+} [-yet-]{+arch+} [-(#127)-]{+over the board+}
@ E11 edit
~ Next connection | the first connection still to make | while the Wire tool is on, its two strips turn blue with a dashed line between [-them. Not built yet (#127)-]{+them+}
@ E12 edit
~ Wire, Bridge, Cut strip tools | [-Electronics-]{+— | small buttons in the strip of the view, in the+} toolbar [-|-]{+as Route and on the key W for Wire;+} Bridge is shown for perfboard and bus-pattern boards, Cut strip for [-stripboard. Not built yet (#127)-]{+stripboard+}
@ E13 edit
~ Underside | a toggle beside [-the-]{+these+} [-view switcher-]{+tools+} |{+ shown for perfboard, stripboard and bus-pattern boards;+} shows the board turned over, labelled "Underside (flipped on X)", with [-top-]{+column 1 at the right, readable words and the+} parts {+of the top +}as [-ghosts. Not built yet (#127)-]{+ghosts+}
@ E14 edit
~ Status block | unmade connections of this layout | lower right; reads "7 unmade", then "0 unmade" when the layout is [-complete. Not built yet (#127)-]{+complete+}
@ S2 edit
~ state no connections yet: the netlist has no connections → the Wires panel reads "No connections yet. Draw a wire, paste a pin list, or choose a pin [-map.". Not built yet (#127)-]{+map."+}
@ S3 edit
~ state complete: no connection left → the Wires panel reads "Every connection is made." with a green [-tick. Not built yet (#127)-]{+tick+}
@ S4 edit
~ state extra wire: a [-wire-]{+wire, a bridge or a strip+} joins pins that the netlist [-does-]{+keeps+} [-not-]{+apart+} → the wire has a red outline and the marker "Extra [-connection".-]{+connection",+} [-Not-]{+and+} [-built-]{+the+} [-yet-]{+Wires+} [-(#127)-]{+panel gives the reason, for example "The wire at a5 joins D2 and GND, which the circuit keeps apart."+}
@ S5 edit
~ state two named nets: a wire would join 5V and GND → the wire is not added, and the [-hint-]{+message+} [-bar-]{+under the board+} reads "This wire would join 5V and GND. Nothing was [-added.". Not built yet (#127)-]{+changed."+}
@ S7 edit
~ state not for milling:[- Route or-] Design check is started while a board with holes is shown → [-"Traces and the-]{+"The+} design check [-are-]{+is+} for boards that are milled. The holes of this board join its parts.", with a button that opens the milled board when the project has one
@ I4 edit
~ W starts the Wire tool; click a hole, [-optional-]{+with Shift+click the+} holes to bend at, then the last hole;{+ Backspace takes a bend back;+} the next connection then lights up; Tab skips to the following [-one;-]{+one and Shift+Tab goes back;+} Esc [-stops. Not built yet (#127)-]{+stops+}
@ I5 edit
~ with Bridge, click between two pads to join them and again to part them; drag over a row of pads for a solder [-trail. Not built yet (#127)-]{+trail+}
@ I6 edit
~ with Cut strip, click a{+ free+} hole to cut the strip there and again to restore [-it. Not built yet (#127)-]{+it+}
@ I7 edit
~ Delete on a wire removes the wire; its connection shows as a dashed line again, and the [-hint-]{+message+} [-bar-]{+under the board+} offers "Remove the connection [-too". Not built yet (#127)-]{+too"+}
@ I8 edit
~ right-click a connection ▸ Remove [-connection-]{+connection, or the button under the list,+} takes it out of the [-netlist.-]{+netlist;+} [-Not-]{+a+} [-built-]{+wire+} [-yet-]{+that+} [-(#127)-]{+made it stays and is then an extra one+}
@ A1 edit
~ arrow keys move a hole cursor one hole at a time; Enter picks or places, {+starts and ends a wire, solders or cuts, +}R turns; the hole, its net and its parts are announced

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -10,3 +10,3 @@
   ToolButton("Board"); ToolButton("Place part")
-  ToolButton("Wire", checked: true).id("E12"); Callout(12)
+  ToolButton("Route")
   ToolButton("Promote ▾").id("E10"); Callout(10)
@@ -35,3 +35,3 @@
       PushButton("Fit"); PushButton("Back to 3D").id("E16"); Callout(16)
-      PushButton("Underside").id("E13"); Callout(13)
+      ToolButton("Wire", checked: true).border(.separator).id("E12"); Callout(12)
       Spacer()
@@ -64,12 +64,7 @@
   HBoxLayout { Callout(8); Label("Wires × 2 · 7 to go").bold() }
-  VStack(spacing: 1) {
-    NetRow(color: .yellow, name: "D9 to R1", done: true)
-    NetRow(color: .black, name: "LED to GND", done: true)
-    NetRow(color: .green, name: "D2 to S1", next: true)
-    NetRow(color: .gray, name: "S1 to GND")
-    NetRow(color: .blue, name: "A0 to sensor")
-    NetRow(color: .red, name: "Sensor to 5V")
-    NetRow(color: .red, name: "5V to rail")
-    NetRow(color: .gray, name: "GND to rail")
-    NetRow(color: .gray, name: "GND rails")
+  VStack(alignment: .leading, spacing: 2) {
+    Label("✓ D9: U1 to R1"); Label("✓ GND: D1 to U1")
+    Label("▸ D2: U1 to S1").bold()
+    Label("○ GND: S1 to U1"); Label("○ A0: U1 to LDR1"); Label("○ 5V: LDR1 to U1")
+    HBoxLayout { PushButton("Remove connection"); Spacer() }
   }
@@ -78,3 +73,3 @@
   HBoxLayout { Callout(9); Label("Wire style").bold() }
-  VBoxLayout(spacing: 6) { RadioButton("Flat jumper", checked: true); RadioButton("Flexible") }.padding(6).id("E9")
+  HBoxLayout(spacing: 6) { RadioButton("Flat jumper", checked: true); RadioButton("Flexible"); Spacer() }.padding(6).id("E9")
   Spacer()
@@ -101,8 +96,14 @@
   }
+  OtherState(when: "A wire is selected", width: 260) {
+    VBoxLayout(spacing: 4) { Label("Wire a18 to a5 · flat jumper · 1.3 in · D2"); HBoxLayout { PushButton("Delete the wire"); Spacer() } }
+  }
+  OtherState(when: "A wire joins what the circuit keeps apart", width: 260) {
+    Label("⚠ The wire at a5 joins D2 and GND, which the circuit keeps apart.").foregroundStyle(.red)
+  }
   OtherState(when: "Promote menu", width: 130) { Label("Milled board"); Label("Perfboard") }
   OtherState(when: "Tools on a perfboard or bus-pattern board", width: 260) {
-    HBoxLayout { ToolButton("Wire"); ToolButton("Bridge"); Spacer() }
+    HBoxLayout { ToolButton("Wire"); ToolButton("Bridge"); ToolButton("Underside").border(.separator).id("E13"); Callout(13) }
   }
-  OtherState(when: "Tools on a stripboard", width: 200) {
-    HBoxLayout { ToolButton("Wire"); ToolButton("Cut strip"); Spacer() }
+  OtherState(when: "Tools on a stripboard", width: 260) {
+    HBoxLayout { ToolButton("Wire"); ToolButton("Cut strip"); ToolButton("Underside"); Spacer() }
   }
```
