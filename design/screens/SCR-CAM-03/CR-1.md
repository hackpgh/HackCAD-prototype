---
id: SCR-CAM-03.CR-1
target: SCR-CAM-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 9324a9a5cf62
to: 02c416ba30d1
---

## Clauses

@ S3 edit
~ state clean: no findings → E5 with a check [-mark and-]{+mark;+} Post G-code [-available-]{+opens DLG-CAM-03 with nothing blocked+}

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,83 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/cam"
+@Screen(title: "router-table-top — HackCAD", id: "SCR-CAM-03", device: .wide)
+
+AppWindow(tab: "CAM", type: "Woodworking", selected: "2 Pocket · T-track slots selected", hint: "Drag the scrubber to any move · Space plays and pauses") tools: {
+  CamTools(on: "Simulate")
+} left: {
+  Label("Job").bold()
+  HBoxLayout(spacing: 4) { Text("Shapeoko 3 XL · 21 × 15 in ·"); Text("✓ fits").foregroundStyle(.green).bold() }.padding(.horizontal, 6).padding(.bottom, 4)
+  VStack(alignment: .leading, spacing: 0) {
+    SetupRow(name: "Setup A · top")
+    OpRow(name: "1 Drill · pin holes", bit: "T3 · 1/8 in flat")
+    OpRow(name: "2 Pocket · T-track slots", bit: "T1 · 1/4 in flat upcut", selected: true)
+    OpRow(name: "3 Contour · bit opening", bit: "T1 · 1/4 in flat upcut")
+    OpRow(name: "4 Drill · screw holes", bit: "T3 · 1/8 in flat")
+    OpRow(name: "5 Countersink · screws", bit: "T5 · 90° V-bit")
+    OpRow(name: "6 Engrave · fence scale", bit: "T2 · 60° V-bit")
+    SetupRow(name: "Setup B · flip on X")
+    OpRow(name: "7 Pocket · recess", bit: "T1 · 1/4 in flat upcut")
+    OpRow(name: "8 Contour · outline, tabs", bit: "T1 · 1/4 in flat upcut")
+    Spacer()
+  }
+  .frame(maxWidth: .infinity, maxHeight: .infinity).background(.surface).border(.separator)
+} viewport: {
+  CamPicture(picture: "SCR-CAM-03/simulation.svg", cube: "shared/cube-iso.svg", height: 574)
+  HStack(alignment: .center, spacing: 8) {
+    VStack(spacing: 4) { Image("SCR-CAM-03/scrubber.svg").resizable().frame(width: 866, height: 60) }.id("E2").ref("F-CAM-4.AC1")
+    Callout(2)
+  }
+  .padding(.top, 4)
+  HStack(spacing: 8) {
+    HStack(spacing: 6) {
+      PushButton("Play"); PushButton("Pause", checked: true); PushButton("Step")
+      Text("Speed").padding(.leading, 14)
+      PushButton("1×"); PushButton("10×", checked: true); PushButton("50×"); PushButton("Fit to 30 s")
+    }
+    .id("E1")
+    Callout(1)
+    Spacer()
+    Text("Setup A · 2 Pocket · 8:45")
+  }
+  .padding(6)
+} right: {
+  Label("Simulation")
+  VBoxLayout(alignment: .leading, spacing: 10) {
+    HStack(alignment: .top, spacing: 6) {
+      VStack { RedLine(text: "3 problems. Posting is blocked.") }.frame(maxWidth: .infinity).id("E5").ref("F-CAM-4.AC2")
+      Callout(5)
+    }
+    HStack(spacing: 6) { Text("Findings").bold(); Callout(4) }
+    VStack(alignment: .leading, spacing: 0) {
+      VStack(alignment: .leading, spacing: 2) { Text("▲ Gouge").bold(); Text("2 Pocket · Setup A · 1.0 mm too deep") }
+        .foregroundStyle(.white).padding(7).frame(maxWidth: .infinity, alignment: .leading).background(.blue)
+      VStack(alignment: .leading, spacing: 2) { HStack(spacing: 4) { Text("▲").foregroundStyle(.red); Text("Uncut material").bold() }; Text("7 Pocket · Setup B · 0.5 mm left") }
+        .padding(7)
+      Divider()
+      VStack(alignment: .leading, spacing: 2) { HStack(spacing: 4) { Text("▲").foregroundStyle(.red); Text("Rapid move through stock").bold() }; Text("8 Contour · Setup B · 2.0 mm deep") }
+        .padding(7)
+    }
+    .frame(maxWidth: .infinity).background(.surface).border(.separator).id("E4").ref("F-CAM-4.AC6")
+    HStack(spacing: 6) { Text("Run time").bold(); Callout(3); Spacer() }
+    VStack(alignment: .leading, spacing: 4) {
+      HStack { Text("Setup A"); Spacer(); Text("31 min") }
+      HStack { Text("Setup B"); Spacer(); Text("18 min") }
+      HStack { Text("Total").bold(); Spacer(); Text("31 min + 18 min").bold() }
+    }
+    .frame(maxWidth: .infinity).id("E3")
+    HStack(spacing: 6) { Text("Finished size").bold(); Callout(6) }
+    VStack(alignment: .leading, spacing: 5) {
+      HStack { Text("").frame(maxWidth: .infinity, alignment: .leading); Text("Reached").frame(width: 70); Text("Asked").frame(width: 66) }.foregroundStyle(.secondary)
+      HStack { Text("Slot width").frame(maxWidth: .infinity, alignment: .leading); Text("0.750 in").frame(width: 70); Text("3/4 in").frame(width: 66) }
+      HStack { Text("Slot depth").frame(maxWidth: .infinity, alignment: .leading); Text("▲ 0.414 in").bold().foregroundStyle(.red).frame(width: 70); Text("3/8 in").frame(width: 66) }
+      HStack { Text("Pin holes").frame(maxWidth: .infinity, alignment: .leading); Text("0.250 in").frame(width: 70); Text("1/4 in").frame(width: 66) }
+    }
+    .padding(7).frame(maxWidth: .infinity).background(.surface).border(.separator).id("E6")
+    Spacer()
+  }
+  .padding(6).frame(maxHeight: .infinity)
+} history: {
+  Step(label: "Stock: 3/4 in MDF"); Step(label: "Table top"); Step(label: "Pocket: slots"); Step(label: "Bit opening"); Step(label: "Screw holes"); Step(label: "Fence scale"); Step(label: "Pocket: recess")
+  RollbackBar()
+}
--- /dev/null
+++ b/scrubber.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 870 60" width="870" height="60" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="870" height="60" fill="#f7f8fa"/><rect x="8" y="30" width="32.4" height="20" rx="2" fill="#c6daf1" stroke="#7d8a97" stroke-width=".8"/><text x="24.2" y="44" text-anchor="middle" fill="#222" font-size="12">1</text><rect x="42.4" y="30" width="153" height="20" rx="2" fill="#c6daf1" stroke="#7d8a97" stroke-width=".8"/><text x="119" y="44" text-anchor="middle" fill="#222" font-size="12">2</text><rect x="197.5" y="30" width="66.9" height="20" rx="2" fill="#c6daf1" stroke="#7d8a97" stroke-width=".8"/><text x="230.9" y="44" text-anchor="middle" fill="#222" font-size="12">3</text><rect x="266.4" y="30" width="49.7" height="20" rx="2" fill="#c6daf1" stroke="#7d8a97" stroke-width=".8"/><text x="291.2" y="44" text-anchor="middle" fill="#222" font-size="12">4</text><rect x="318" y="30" width="49.7" height="20" rx="2" fill="#c6daf1" stroke="#7d8a97" stroke-width=".8"/><text x="342.9" y="44" text-anchor="middle" fill="#222" font-size="12">5</text><rect x="369.7" y="30" width="170.2" height="20" rx="2" fill="#c6daf1" stroke="#7d8a97" stroke-width=".8"/><text x="454.8" y="44" text-anchor="middle" fill="#222" font-size="12">6</text><rect x="552" y="30" width="135.8" height="20" rx="2" fill="#d9d3ec" stroke="#7d8a97" stroke-width=".8"/><text x="619.9" y="44" text-anchor="middle" fill="#222" font-size="12">7</text><rect x="689.8" y="30" width="170.2" height="20" rx="2" fill="#d9d3ec" stroke="#7d8a97" stroke-width=".8"/><text x="774.9" y="44" text-anchor="middle" fill="#222" font-size="12">8</text><text x="8" y="19" fill="#222" font-weight="700">Setup A</text><text x="552" y="19" fill="#222" font-weight="700">Setup B</text><path d="M158.7 10l8 14h-16z" fill="#c81e1e" stroke="#fff"/><path d="M655.3 10l8 14h-16z" fill="#c81e1e" stroke="#fff"/><path d="M827.6 10l8 14h-16z" fill="#c81e1e" stroke="#fff"/><rect x="155.7" y="26" width="6" height="30" rx="3" fill="#1f6fd0" stroke="#fff"/></svg>
\ No newline at end of file
--- /dev/null
+++ b/simulation.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 904 574" width="904" height="574" font-family="Helvetica,Arial,sans-serif" font-size="13"><rect width="904" height="574" fill="#f7f8fa"/><pattern id="h" width="6" height="6" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="6" height="6" fill="#f3a5a5"/><path d="M0 0v6" stroke="#c81e1e" stroke-width="2.6"/></pattern><path d="M470.2 519.1L759.9 351.9L759.9 335.2L470.2 502.4z" fill="#b3a482" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M64.7 268.3L470.2 502.4L759.9 335.2L354.4 101z" fill="#d8cdb8" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><path d="M64.7 285L470.2 519.1L470.2 502.4L129.9 305.9L129.9 314.3L115.4 305.9L115.4 297.5L64.7 268.3z" fill="#c3b597" stroke="#6b7278" stroke-width="1.3" stroke-linejoin="round" /><clipPath id="s0"><path d="M115.4 297.5L115.4 305.9L129.9 314.3L129.9 305.9L297.9 208.9L299.9 207.2L300.8 205.2L300.5 203.2L299 201.3L296.5 199.9L293.3 199L289.7 198.8L286.3 199.4L283.4 200.5z"/></clipPath><path d="M115.4 297.5L115.4 305.9L129.9 314.3L129.9 305.9L297.9 208.9L299.9 207.2L300.8 205.2L300.5 203.2L299 201.3L296.5 199.9L293.3 199L289.7 198.8L286.3 199.4L283.4 200.5z" fill="#8f8162" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><g clip-path="url(#s0)"><path d="M115.4 305.9L129.9 314.3L305.6 212.8L291.1 204.4z" fill="#c0b190" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M240.9 234.2L255.4 242.6L305.6 213.6L291.1 205.2z" fill="url(#h)" stroke="#c81e1e" stroke-width="1.5" stroke-linejoin="round" /></g><path d="M115.4 297.5L115.4 305.9L129.9 314.3L129.9 305.9L297.9 208.9L299.9 207.2L300.8 205.2L300.5 203.2L299 201.3L296.5 199.9L293.3 199L289.7 198.8L286.3 199.4L283.4 200.5z" fill="none" stroke="#6b7278" stroke-width="1" stroke-linejoin="round" /><path d="M222.3 192L223.3 191.1L223.5 189.9L222.9 188.9L221.5 188.1L219.7 187.7L217.7 187.8L216.1 188.4L215.1 189.4L214.8 190.5L215.5 191.6L216.9 192.4L218.7 192.7L220.6 192.6z" fill="#3d4650" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M608.5 415L609.5 414.1L609.8 412.9L609.1 411.9L607.7 411.1L605.9 410.7L604 410.8L602.3 411.4L601.3 412.4L601.1 413.5L601.7 414.6L603.1 415.4L604.9 415.7L606.9 415.6z" fill="#3d4650" stroke="#6b7278" stroke-width="0.8" stroke-linejoin="round" /><path d="M290.6 204.7L410.4 135.6" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" opacity="0.45"/><path d="M414.2 467.9L700 302.8" fill="none" stroke="#1f6fd0" stroke-width="1.6" stroke-linejoin="round" opacity="0.45"/><path d="M283.4 215.6V181.3h6.8V215.6a3.4 2 0 0 1 -6.8 0z" fill="#aab2ba" stroke="#5f676e" stroke-width="1.2"/><ellipse cx="286.8" cy="181.3" rx="3.4" ry="2" fill="#eef1f4" stroke="#5f676e" stroke-width="1.2"/><path d="M281.3 181.3V130h10.9V181.3a5.5 3.2 0 0 1 -10.9 0z" fill="#d4d9de" stroke="#5f676e" stroke-width="1.2"/><ellipse cx="286.8" cy="130" rx="5.5" ry="3.2" fill="#eef1f4" stroke="#5f676e" stroke-width="1.2"/><path d="M275.3 227.9L381.3 205.9" stroke="#c81e1e" stroke-width="1.4"/><rect x="382.3" y="194.9" width="142" height="22" rx="3" fill="#fff" stroke="#c81e1e"/><text x="453.3" y="210.4" text-anchor="middle" fill="#b01717" font-weight="700">▲ 1.0 mm too deep</text></svg>
\ No newline at end of file
```
