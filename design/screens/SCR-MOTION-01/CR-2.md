---
id: SCR-MOTION-01.CR-2
target: SCR-MOTION-01
kind: correction
version: pending
date: 2027-01-01
issue: "#111"
summary: "As built (#111): the Motion panel keeps its studies in a list, has Custom beside the quick tests, plots up to six joints with their names at the curves, says what was not checked, shows when a result is out of date and lets parts be dragged at the start of a study; Motion stands in the Assembly toolbar; mockup redrawn"
pins: [definition@0.12.4]
from: d128bbb7cb4e
to: 08be44d76598
---

## Clauses

@ E1 edit
~ Quick tests | joints | Test full travel, One turn of motor, [-and -]Press buttons{+ and Custom; a click adds the study to the project and runs it at once+}
@ E3 replace
- Plot | joint values | Any joint's value over the study, with its lowest, highest and range, such as "swings 43°"
+ Plot | joint values | Up to six joints, picked in the menu Plot, each with its lowest, highest and range, such as "swings 43°"; the curves carry the names of their joints at the end, and the one from before a change is dashed; in a window too low for curves the ranges stay
@ E6 edit
~ Results | checks | Collisions with parts and time, then tight clearances such as "Camera is 12 mm from Idler end plate at 500 [-mm"-]{+mm", what overlaps before anything moves, what was not checked and why; for Press buttons a line for each switch+}
@ E7 edit
~ Custom | member | [-Values-]{+Of a study made with Custom: a table with the values+} of each joint over time, [-for-]{+where+} [-members-]{+times+} [-who-]{+and+} [-want-]{+joints+} [-them-]{+can be added+}
@ E8 edit
~ Run again | study | Appears when a [-parameter-]{+parameter, a joint or a part+} has changed since the run
@ E9 insert after E8
+ Studies | project | The studies that are kept with the project, to choose one; a cross deletes the chosen one
@ S3 edit
~ state collision: → playback stopped at the first contact, parts outlined in red with [-hatching-]{+hatching; Show all collisions goes on to the end of the movement+}
@ S4 edit
~ state out of date: → plot greyed with Run again{+ and a line that says so; the scrubber moves the plot's cursor and no longer the model+}
@ S6 insert after S5
+ state running: → a line says that it works and that Esc stops it; what was not looked at reads "not checked"
@ I3 insert after I2
+ While the study stands at its start, a part can be dragged by hand, and what is linked goes with it; that is one step to undo
@ A1 edit
~ The scrubber moves with the arrow keys and reads the time and the plotted [-value-]{+value; Space plays and pauses, Esc closes the panel+}
@ A2 edit
~ With reduced motion on, Play moves in [-steps-]{+steps, one each second+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -7,3 +7,3 @@
   Titled(title: "flying toaster") {
-    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Rocker at −6°", hint: "Drag the scrubber to move the model to any moment") tools: {
+    AppWindow(tabs: ["Model", "Assembly", "Drawing", "CAM", "Print"], tab: "Assembly", type: "3D print", units: "mm · 0.01", selected: "Rocker at −6°", hint: "Drag the scrubber to move the model to any moment · Space plays and pauses · Esc closes") tools: {
       AssemblyTools(on: "Motion")
@@ -35,5 +35,5 @@
           HStack(spacing: 8) {
-            Label("Plot"); ComboBox(items: ["Rocker angle", "Crank angle"], currentText: "Rocker angle").frame(width: 150); Callout(3)
+            PushButton("Plot ▾"); Callout(3)
+            Text("Rocker on Body right: lowest −21° · highest 22°,"); Text("swings 43°").bold()
             Spacer()
-            Text("lowest −21° · highest 22°,"); Text("swings 43°").bold()
           }
@@ -46,7 +46,12 @@
       VBoxLayout(alignment: .leading, spacing: 11) {
-        HStack(spacing: 8) { Text("Motion").bold(); Spacer(); Text("Quick tests"); Callout(1) }
+        Text("Motion").bold()
+        HStack(spacing: 6) {
+          HStack(spacing: 6) { ComboBox(items: ["One turn of Crank on N20 motor", "Test full travel"], currentText: "One turn of Crank on N20 motor").frame(width: 212); PushButton("×") }.id("E9"); Callout(9)
+        }
+        HStack(spacing: 8) { Text("Quick tests").foregroundStyle(.secondary); Callout(1) }
         VStack(spacing: 5) {
           PushButton("Test full travel").frame(maxWidth: .infinity)
-          PushButton("One turn of motor", checked: true).frame(maxWidth: .infinity)
+          PushButton("One turn of motor").frame(maxWidth: .infinity)
           PushButton("Press buttons").frame(maxWidth: .infinity)
+          PushButton("Custom").frame(maxWidth: .infinity)
         }
@@ -65,7 +70,6 @@
           Text("Tight clearances").foregroundStyle(.secondary)
-          Text("Coupler is 0.8 mm from Body at 0.42 s")
+          PushButton("Coupler is 0.8 mm from Body at 151°").frame(maxWidth: .infinity)
+          Text("Parts that a joint connects are not compared with each other.")
         }
         .padding(8).frame(maxWidth: .infinity, alignment: .leading).background(.surface).border(.separator).cornerRadius(3).id("E6")
-        HStack(spacing: 8) { Text("Custom").bold(); Callout(7) }
-        TableWidget(columns: ["Time", "Crank", "Rocker"], rows: [["0 s", "0°", "18°"], ["0.5 s", "180°", "−17°"], ["1 s", "360°", "18°"]]).id("E7")
         Spacer()
@@ -74,3 +78,3 @@
     } history: {
-      Step(label: "Make links"); Step(label: "Joints"); Step(label: "Drive: N20 motor"); Step(label: "Wing"); Step(label: "Motion study", state: "active"); RollbackBar()
+      Step(label: "Make links"); Step(label: "Joints"); Step(label: "Drive: N20 motor"); Step(label: "Wing", state: "active"); RollbackBar()
     }
@@ -79,3 +83,3 @@
     HStack(spacing: 8) {
-      Label("Plot"); ComboBox(items: ["Rocker angle"], currentText: "Rocker angle").frame(width: 150); Spacer()
+      PushButton("Plot ▾"); Text("Rocker on Body right: lowest −21° · highest 22°, swings 43°"); Spacer()
       PushButton("Run again", default: true).id("E8"); Callout(8)
@@ -83,2 +87,11 @@
     Image("SCR-MOTION-01/plot-old.svg").resizable().frame(width: 640, height: 170)
+    Text("Something was changed since this run: it shows the model as it was")
+  }
+  OtherState(when: "A study made with Custom shows its table below the results", width: 664) {
+    VStack(alignment: .leading, spacing: 8) {
+      HStack(spacing: 8) {
+        TableWidget(columns: ["Time (s)", "Crank on N20 motor (°)"], rows: [["0", "0"], ["1", "90"], ["2", "45"]]).frame(width: 300).id("E7"); Callout(7)
+      }
+      HStack(spacing: 8) { PushButton("Add a time"); PushButton("Add a joint ▾") }
+    }
   }
--- a/plot-old.svg
+++ b/plot-old.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 170" width="640" height="170" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="640" height="170" fill="#ffffff"/><path d="M48 118L620 118" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="122" fill="#4a5157" font-size="12" text-anchor="end">−30°</text><path d="M48 92.5L620 92.5" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="96.5" fill="#4a5157" font-size="12" text-anchor="end">−15°</text><path d="M48 67L620 67" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="71" fill="#4a5157" font-size="12" text-anchor="end">0°</text><path d="M48 41.5L620 41.5" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="45.5" fill="#4a5157" font-size="12" text-anchor="end">15°</text><path d="M48 16L620 16" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="20" fill="#4a5157" font-size="12" text-anchor="end">30°</text><path d="M48 37.2L54.4 39.2L60.7 41.3L67.1 43.7L73.4 46.2L79.8 48.8L86.1 51.5L92.5 54.3L98.8 57.2L105.2 60.1L111.6 62.9L117.9 65.8L124.3 68.6L130.6 71.3L137 74L143.3 76.6L149.7 79.1L156 81.4L162.4 83.7L168.8 85.8L175.1 87.9L181.5 89.8L187.8 91.5L194.2 93.2L200.5 94.7L206.9 96.1L213.2 97.3L219.6 98.5L226 99.4L232.3 100.3L238.7 101L245 101.6L251.4 102.1L257.7 102.4L264.1 102.6L270.4 102.7L276.8 102.7L283.2 102.5L289.5 102.2L295.9 101.7L302.2 101.2L308.6 100.5L314.9 99.7L321.3 98.8L327.6 97.8L334 96.6L340.4 95.4L346.7 94L353.1 92.5L359.4 91L365.8 89.3L372.1 87.6L378.5 85.7L384.8 83.8L391.2 81.8L397.6 79.8L403.9 77.6L410.3 75.5L416.6 73.2L423 71L429.3 68.7L435.7 66.3L442 64L448.4 61.7L454.8 59.3L461.1 57L467.5 54.7L473.8 52.4L480.2 50.1L486.5 48L492.9 45.8L499.2 43.8L505.6 41.8L512 40L518.3 38.3L524.7 36.7L531 35.2L537.4 33.9L543.7 32.8L550.1 31.8L556.4 31.1L562.8 30.6L569.2 30.3L575.5 30.3L581.9 30.5L588.2 31L594.6 31.7L600.9 32.7L607.3 34L613.6 35.5L620 37.2" fill="none" stroke="#a0a6ac" stroke-width="2.4" stroke-dasharray="6 4"/><circle cx="573.9" cy="30.3" r="3.5" fill="#fff" stroke="#a0a6ac" stroke-width="2"/><text x="573.9" y="50.3" fill="#7a8087" font-size="12" text-anchor="middle">highest 22°</text><circle cx="270.4" cy="102.7" r="3.5" fill="#fff" stroke="#a0a6ac" stroke-width="2"/><text x="270.4" y="92.7" fill="#7a8087" font-size="12" text-anchor="middle">lowest −21°</text><rect x="48" y="133.5" width="572" height="5" rx="2.5" fill="#d9dde1" stroke="#b9c0c7" stroke-width="1"/><circle cx="143.3" cy="136" r="8" fill="#eceeef" stroke="#a0a6ac" stroke-width="2.2"/><text x="48" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0 s</text><text x="191" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0.25 s</text><text x="334" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0.5 s</text><text x="477" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0.75 s</text><text x="620" y="158" fill="#4a5157" font-size="12" text-anchor="middle">1 s</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 640 170" width="640" height="170" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="640" height="170" fill="#ffffff"/><path d="M48 118L620 118" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="122" fill="#4a5157" font-size="12" text-anchor="end">−30°</text><path d="M48 92.5L620 92.5" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="96.5" fill="#4a5157" font-size="12" text-anchor="end">−15°</text><path d="M48 67L620 67" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="71" fill="#4a5157" font-size="12" text-anchor="end">0°</text><path d="M48 41.5L620 41.5" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="45.5" fill="#4a5157" font-size="12" text-anchor="end">15°</text><path d="M48 16L620 16" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="20" fill="#4a5157" font-size="12" text-anchor="end">30°</text><path d="M48 37.2L54.4 39.2L60.7 41.3L67.1 43.7L73.4 46.2L79.8 48.8L86.1 51.5L92.5 54.3L98.8 57.2L105.2 60.1L111.6 62.9L117.9 65.8L124.3 68.6L130.6 71.3L137 74L143.3 76.6L149.7 79.1L156 81.4L162.4 83.7L168.8 85.8L175.1 87.9L181.5 89.8L187.8 91.5L194.2 93.2L200.5 94.7L206.9 96.1L213.2 97.3L219.6 98.5L226 99.4L232.3 100.3L238.7 101L245 101.6L251.4 102.1L257.7 102.4L264.1 102.6L270.4 102.7L276.8 102.7L283.2 102.5L289.5 102.2L295.9 101.7L302.2 101.2L308.6 100.5L314.9 99.7L321.3 98.8L327.6 97.8L334 96.6L340.4 95.4L346.7 94L353.1 92.5L359.4 91L365.8 89.3L372.1 87.6L378.5 85.7L384.8 83.8L391.2 81.8L397.6 79.8L403.9 77.6L410.3 75.5L416.6 73.2L423 71L429.3 68.7L435.7 66.3L442 64L448.4 61.7L454.8 59.3L461.1 57L467.5 54.7L473.8 52.4L480.2 50.1L486.5 48L492.9 45.8L499.2 43.8L505.6 41.8L512 40L518.3 38.3L524.7 36.7L531 35.2L537.4 33.9L543.7 32.8L550.1 31.8L556.4 31.1L562.8 30.6L569.2 30.3L575.5 30.3L581.9 30.5L588.2 31L594.6 31.7L600.9 32.7L607.3 34L613.6 35.5L620 37.2" fill="none" stroke="#a0a6ac" stroke-width="2.4" stroke-dasharray="6 4"/><circle cx="573.9" cy="30.3" r="3.5" fill="#fff" stroke="#a0a6ac" stroke-width="2"/><circle cx="270.4" cy="102.7" r="3.5" fill="#fff" stroke="#a0a6ac" stroke-width="2"/><rect x="48" y="133.5" width="572" height="5" rx="2.5" fill="#d9dde1" stroke="#b9c0c7" stroke-width="1"/><circle cx="143.3" cy="136" r="8" fill="#eceeef" stroke="#a0a6ac" stroke-width="2.2"/><text x="48" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0 s</text><text x="191" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0.25 s</text><text x="334" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0.5 s</text><text x="477" y="158" fill="#4a5157" font-size="12" text-anchor="middle">0.75 s</text><text x="620" y="158" fill="#4a5157" font-size="12" text-anchor="middle">1 s</text><text x="620" y="62" fill="#7a8087" font-size="12" text-anchor="end">Rocker on Body right</text></svg>
\ No newline at end of file
--- a/plot.svg
+++ b/plot.svg
@@ -1 +1 @@
-<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 872 232" width="872" height="232" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="872" height="232" fill="#ffffff"/><path d="M48 180L852 180" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="184" fill="#4a5157" font-size="12" text-anchor="end">−30°</text><path d="M48 139L852 139" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="143" fill="#4a5157" font-size="12" text-anchor="end">−15°</text><path d="M48 98L852 98" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="102" fill="#4a5157" font-size="12" text-anchor="end">0°</text><path d="M48 57L852 57" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="61" fill="#4a5157" font-size="12" text-anchor="end">15°</text><path d="M48 16L852 16" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="20" fill="#4a5157" font-size="12" text-anchor="end">30°</text><path d="M48 50.1L56.9 53.3L65.9 56.7L74.8 60.5L83.7 64.5L92.7 68.8L101.6 73.1L110.5 77.6L119.5 82.2L128.4 86.8L137.3 91.5L146.3 96L155.2 100.5L164.1 104.9L173.1 109.2L182 113.4L190.9 117.4L199.9 121.2L208.8 124.9L217.7 128.3L226.7 131.6L235.6 134.6L244.5 137.5L253.5 140.1L262.4 142.5L271.3 144.8L280.3 146.8L289.2 148.6L298.1 150.2L307.1 151.5L316 152.7L324.9 153.7L333.9 154.4L342.8 154.9L351.7 155.3L360.7 155.4L369.6 155.3L378.5 155L387.5 154.6L396.4 153.9L405.3 153L414.3 151.9L423.2 150.6L432.1 149.1L441.1 147.5L450 145.6L458.9 143.6L467.9 141.4L476.8 139.1L485.7 136.6L494.7 133.9L503.6 131.1L512.5 128.1L521.5 125L530.4 121.8L539.3 118.5L548.3 115.1L557.2 111.6L566.1 108L575.1 104.4L584 100.7L592.9 97L601.9 93.2L610.8 89.4L619.7 85.6L628.7 81.9L637.6 78.2L646.5 74.5L655.5 70.9L664.4 67.4L673.3 64L682.3 60.7L691.2 57.5L700.1 54.6L709.1 51.8L718 49.2L726.9 46.9L735.9 44.8L744.8 43L753.7 41.5L762.7 40.3L771.6 39.5L780.5 39L789.5 39L798.4 39.3L807.3 40.1L816.3 41.3L825.2 42.9L834.1 44.9L843.1 47.3L852 50.1" fill="none" stroke="#1f6fd0" stroke-width="2.4"/><circle cx="787.2" cy="39" r="3.5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><text x="787.2" y="59" fill="#4a5157" font-size="12" text-anchor="middle">highest 22°</text><circle cx="360.7" cy="155.4" r="3.5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><text x="360.7" y="145.4" fill="#4a5157" font-size="12" text-anchor="middle">lowest −21°</text><path d="M182 12L182 198" fill="none" stroke="#222" stroke-width="1.4"/><circle cx="182" cy="113.4" r="4.5" fill="#1f6fd0" stroke="#fff" stroke-width="1.5"/><rect x="48" y="195.5" width="804" height="5" rx="2.5" fill="#d9dde1" stroke="#b9c0c7" stroke-width="1"/><rect x="48" y="195.5" width="134" height="5" rx="2.5" fill="#1f6fd0" stroke="none" stroke-width="0"/><circle cx="182" cy="198" r="8" fill="#fff" stroke="#1f6fd0" stroke-width="2.2"/><text x="48" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0 s</text><text x="249" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0.25 s</text><text x="450" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0.5 s</text><text x="651" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0.75 s</text><text x="852" y="220" fill="#4a5157" font-size="12" text-anchor="middle">1 s</text><rect x="189" y="8.5" width="86.8" height="22.5" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="196" y="24" fill="#222" font-size="12.5">0.17 s · −6°</text></svg>
\ No newline at end of file
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 872 232" width="872" height="232" font-family="Helvetica,Arial,sans-serif" stroke-linejoin="round"><rect width="872" height="232" fill="#ffffff"/><path d="M48 180L852 180" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="184" fill="#4a5157" font-size="12" text-anchor="end">−30°</text><path d="M48 139L852 139" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="143" fill="#4a5157" font-size="12" text-anchor="end">−15°</text><path d="M48 98L852 98" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="102" fill="#4a5157" font-size="12" text-anchor="end">0°</text><path d="M48 57L852 57" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="61" fill="#4a5157" font-size="12" text-anchor="end">15°</text><path d="M48 16L852 16" fill="none" stroke="#d9dde1" stroke-width="1"/><text x="40" y="20" fill="#4a5157" font-size="12" text-anchor="end">30°</text><path d="M48 50.1L56.9 53.3L65.9 56.7L74.8 60.5L83.7 64.5L92.7 68.8L101.6 73.1L110.5 77.6L119.5 82.2L128.4 86.8L137.3 91.5L146.3 96L155.2 100.5L164.1 104.9L173.1 109.2L182 113.4L190.9 117.4L199.9 121.2L208.8 124.9L217.7 128.3L226.7 131.6L235.6 134.6L244.5 137.5L253.5 140.1L262.4 142.5L271.3 144.8L280.3 146.8L289.2 148.6L298.1 150.2L307.1 151.5L316 152.7L324.9 153.7L333.9 154.4L342.8 154.9L351.7 155.3L360.7 155.4L369.6 155.3L378.5 155L387.5 154.6L396.4 153.9L405.3 153L414.3 151.9L423.2 150.6L432.1 149.1L441.1 147.5L450 145.6L458.9 143.6L467.9 141.4L476.8 139.1L485.7 136.6L494.7 133.9L503.6 131.1L512.5 128.1L521.5 125L530.4 121.8L539.3 118.5L548.3 115.1L557.2 111.6L566.1 108L575.1 104.4L584 100.7L592.9 97L601.9 93.2L610.8 89.4L619.7 85.6L628.7 81.9L637.6 78.2L646.5 74.5L655.5 70.9L664.4 67.4L673.3 64L682.3 60.7L691.2 57.5L700.1 54.6L709.1 51.8L718 49.2L726.9 46.9L735.9 44.8L744.8 43L753.7 41.5L762.7 40.3L771.6 39.5L780.5 39L789.5 39L798.4 39.3L807.3 40.1L816.3 41.3L825.2 42.9L834.1 44.9L843.1 47.3L852 50.1" fill="none" stroke="#1f6fd0" stroke-width="2.4"/><circle cx="787.2" cy="39" r="3.5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><circle cx="360.7" cy="155.4" r="3.5" fill="#fff" stroke="#1f6fd0" stroke-width="2"/><path d="M182 12L182 198" fill="none" stroke="#222" stroke-width="1.4"/><circle cx="182" cy="113.4" r="4.5" fill="#1f6fd0" stroke="#fff" stroke-width="1.5"/><rect x="48" y="195.5" width="804" height="5" rx="2.5" fill="#d9dde1" stroke="#b9c0c7" stroke-width="1"/><rect x="48" y="195.5" width="134" height="5" rx="2.5" fill="#1f6fd0" stroke="none" stroke-width="0"/><circle cx="182" cy="198" r="8" fill="#fff" stroke="#1f6fd0" stroke-width="2.2"/><text x="48" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0 s</text><text x="249" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0.25 s</text><text x="450" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0.5 s</text><text x="651" y="220" fill="#4a5157" font-size="12" text-anchor="middle">0.75 s</text><text x="852" y="220" fill="#4a5157" font-size="12" text-anchor="middle">1 s</text><rect x="189" y="8.5" width="86.8" height="22.5" rx="3" fill="#fff" stroke="#1f6fd0"/><text x="196" y="24" fill="#222" font-size="12.5">0.17 s · −6°</text><text x="852" y="72" fill="#1f6fd0" font-size="12" text-anchor="end">Rocker on Body right</text></svg>
\ No newline at end of file
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 One click for the usual tests, with the plot and the model always showing the same moment.
+
+The studies are kept as what was asked. Their results are worked out again, so after a project is opened the panel offers Run and shows no old result. Nothing that the panel plays is a step of the history; adding, changing or deleting a study is one.
```
