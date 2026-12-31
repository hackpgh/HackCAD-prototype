---
id: SCR-CAM-03.CR-2
target: SCR-CAM-03
kind: revision
version: pending
date: 2026-12-30
issue: "#95"
summary: "as built (#95): the simulation finds what could go wrong before a bit moves, plays the job in the view, estimates its run time and checks the grip; it names what it does not know"
pins: [definition@0.12.4]
from: 02c416ba30d1
to: 9db3d0377f1f
---

## Clauses

@ E1 edit
~ [-Play, Pause, Step-]{+Playback+} | simulation | [-Steps-]{+One+} [-move-]{+button+} [-by-]{+for+} [-one-]{+Play and Pause, Step to the end of the next+} tool [-move;-]{+move,+} speed 1×, 10×, 50× or Fit to 30 [-s-]{+s, and beside them the setup, operation and time that are shown+}
@ E2 edit
~ Scrubber | simulation time | One line{+ under the view+} for the whole job, divided by operation and setup; findings are marked on it
@ E5 edit
~ Result line | simulation | "0 warnings. Ready to post." with a check mark, [-or -]"3 problems. Posting is blocked." with a red [-triangle-]{+triangle, or "0 warnings, but not ready to post" with what is still to do, such as the grip that nobody confirmed+}
@ E7 insert after E6
+ What it does not know | simulation | Under "What this simulation does not know", with every result, also a clean one: what was not looked at and what was assumed
@ E8 insert after E7
+ Notes | simulation | Under "Good to know": what is no problem but worth reading, such as inside corners that stay round
@ S1 edit
~ state not run: no simulation for the current job → the stock uncut, [-with-]{+"Not+} [-Simulate-]{+simulated", and Simulate, or the reason why it cannot be simulated yet+}
@ S3 edit
~ state clean: no findings{+ and nothing left to do+} → E5 with a check mark; {+nothing of the simulation blocks +}Post G-code [-opens-]{+in+} DLG-CAM-03[- with nothing blocked-]
@ S5 edit
~ state out of date: the job changed → the old picture is greyed with "Changed since this simulation"{+ and Simulate again+}
@ I1 replace
- entry: Simulate in the toolbar
+ entry: Simulate in the toolbar. The panel stands where the job stood, and Close shows the job again and keeps the result
@ I3 edit
~ A cancelled{+ or failed+} simulation counts as not run
@ A1 edit
~ The scrubber moves with the arrow keys by one second and with Page Up and Page Down by one operation; it reads out the operation and [-time-]{+time; Home and End go to the start and the end, and Space plays and pauses+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -5,21 +5,10 @@
 
-AppWindow(tab: "CAM", type: "Woodworking", selected: "2 Pocket · T-track slots selected", hint: "Drag the scrubber to any move · Space plays and pauses") tools: {
+AppWindow(tab: "CAM", type: "Woodworking", selected: "Nothing selected", hint: "Drag the scrubber to any move · Space plays and pauses") tools: {
   CamTools(on: "Simulate")
 } left: {
-  Label("Job").bold()
-  HBoxLayout(spacing: 4) { Text("Shapeoko 3 XL · 21 × 15 in ·"); Text("✓ fits").foregroundStyle(.green).bold() }.padding(.horizontal, 6).padding(.bottom, 4)
-  VStack(alignment: .leading, spacing: 0) {
-    SetupRow(name: "Setup A · top")
-    OpRow(name: "1 Drill · pin holes", bit: "T3 · 1/8 in flat")
-    OpRow(name: "2 Pocket · T-track slots", bit: "T1 · 1/4 in flat upcut", selected: true)
-    OpRow(name: "3 Contour · bit opening", bit: "T1 · 1/4 in flat upcut")
-    OpRow(name: "4 Drill · screw holes", bit: "T3 · 1/8 in flat")
-    OpRow(name: "5 Countersink · screws", bit: "T5 · 90° V-bit")
-    OpRow(name: "6 Engrave · fence scale", bit: "T2 · 60° V-bit")
-    SetupRow(name: "Setup B · flip on X")
-    OpRow(name: "7 Pocket · recess", bit: "T1 · 1/4 in flat upcut")
-    OpRow(name: "8 Contour · outline, tabs", bit: "T1 · 1/4 in flat upcut")
-    Spacer()
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Table top").selected()
   }
-  .frame(maxWidth: .infinity, maxHeight: .infinity).background(.surface).border(.separator)
+  .frame(maxHeight: .infinity)
 } viewport: {
@@ -33,3 +22,3 @@
     HStack(spacing: 6) {
-      PushButton("Play"); PushButton("Pause", checked: true); PushButton("Step")
+      PushButton("Play"); PushButton("Step")
       Text("Speed").padding(.leading, 14)
@@ -40,3 +29,3 @@
     Spacer()
-    Text("Setup A · 2 Pocket · 8:45")
+    Text("Setup A · 2 Pocket: slots · 8:45")
   }
@@ -76,3 +65,12 @@
     .padding(7).frame(maxWidth: .infinity).background(.surface).border(.separator).id("E6")
+    HStack(spacing: 6) { Text("What this simulation does not know").bold(); Callout(7) }
+    VStack(alignment: .leading, spacing: 4) {
+      Text("Whether the bit bends or runs out of true, and whether the part comes loose.")
+      Text("How fast your machine speeds up: 400 mm/s² is assumed.")
+    }
+    .frame(maxWidth: .infinity).id("E7")
+    HStack(spacing: 6) { Text("Good to know").bold(); Callout(8) }
+    VStack(alignment: .leading, spacing: 4) { Text("2 Pocket · Setup A: inside corners stay round, as the bit is.") }.frame(maxWidth: .infinity).id("E8")
     Spacer()
+    PushButton("Close")
   }
```
